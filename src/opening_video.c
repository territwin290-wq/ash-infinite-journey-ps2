#include <libmpeg.h>
#include <dma_tags.h>
#include <gif_tags.h>
#include <gs_psm.h>
#include <gs_gp.h>
#include <kernel.h>
#include <delaythread.h>
#include <dma.h>
#include <draw.h>
#include <fcntl.h>
#include <stdlib.h>
#include <graph.h>
#include <packet.h>
#include <stdio.h>
#include <unistd.h>
#include <malloc.h>
#include <libpad.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <audsrv.h>

#define OPENING_VIDEO_FILE "cdrom0:\\AIJ_OPENING.M2V;1"
#define OPENING_AUDIO_FILE "cdrom0:\\AIJ_OPENING.PCM;1"
#define OPENING_TEST_AUDIO_FILE "cdrom0:\\AIJ_AUDIO_TEST.PCM;1"
#define OPENING_SAMPLE_AUDIO_FILE "cdrom0:\\AIJ_OPENING_SAMPLE.PCM;1"
#define OPENING_15SEC_AUDIO_FILE "cdrom0:\\AIJ_OPENING_15SEC.PCM;1"
#define OPENING_30SEC_AUDIO_FILE "cdrom0:\\AIJ_OPENING_30SEC.PCM;1"
#define OPENING_60SEC_AUDIO_FILE "cdrom0:\\AIJ_OPENING_60SEC.PCM;1"
#define OPENING_AUDIO_IRX "cdrom0:\\AUDSRV.IRX;1"
#define OPENING_MAX_SIZE (1024 * 1024 * 24)

typedef struct InitCBParam {
    MPEGSequenceInfo *m_pInfo;
    void *m_pData;
    packet_t *m_XFerPck;
    packet_t *m_DrawPck;
    int m_TexAddr;
} InitCBParam;

static unsigned char *s_pMPEGData;
static unsigned char *s_pTransferPtr;
static unsigned int s_MPEGDataSize;
static int s_OpeningSkip;

static int SetDMA(void *userdata);
static void *InitCB(void *userdata, MPEGSequenceInfo *info);

void play_opening_video(void)
{
    packet_t *packet = NULL;
    qword_t *q;
    framebuffer_t frame;
    zbuffer_t z;
    InitCBParam info;
    int fd = -1;
    long fileSize;
    s64 pts = 0, curPTS = 0;
    int decoderReady = 0;
    int audioReady = 0;
    int audioOnlyTest = 0;
    int audioToneTest = 0;
    int audioFileTest = 0;
    int audioSampleTest = 0;
    int audio15secTest = 0;
    int audio30secTest = 0;
    int audio60secTest = 0;
    FILE *audioFile = NULL;
    unsigned short previous = 0xFFFF;

    s_OpeningSkip = 0;
    frame.width = 640;
    frame.height = 512;
    frame.mask = 0;
    frame.psm = GS_PSM_32;
    frame.address = graph_vram_allocate(frame.width, frame.height, frame.psm, GRAPH_ALIGN_PAGE);
    if (frame.address < 0) return;

    z.enable = 0;
    z.mask = 0;
    z.method = 0;
    z.zsm = 0;
    z.address = 0;

    packet = packet_init(100, PACKET_NORMAL);
    if (!packet) return;

    fd = open(OPENING_VIDEO_FILE, O_RDONLY);
    if (fd < 0) goto cleanup;
    fileSize = lseek(fd, 0, SEEK_END);
    if (fileSize <= 0 || fileSize > OPENING_MAX_SIZE) goto cleanup;
    if (lseek(fd, 0, SEEK_SET) < 0) goto cleanup;

    s_pMPEGData = (unsigned char *)memalign(64, fileSize);
    if (!s_pMPEGData) goto cleanup;
    s_pTransferPtr = s_pMPEGData;
    s_MPEGDataSize = (unsigned int)fileSize;
    if (read(fd, s_pMPEGData, fileSize) != fileSize) goto cleanup;
    close(fd);
    fd = -1;

    /* Start the PS2 audio service and prepare PCM streaming. */
    SifLoadModule("rom0:LIBSD", 0, NULL);
    if (SifLoadModule(OPENING_AUDIO_IRX, 0, NULL) >= 0 && audsrv_init() == 0) {
        struct audsrv_fmt_t format;
        format.bits = 16;
        format.freq = 22050;
        format.channels = 2;
        if (audsrv_set_format(&format) == 0) {
            audsrv_set_volume(MAX_VOLUME);
            audioFile = fopen(OPENING_AUDIO_FILE, "rb");
            if (audioFile) {
                audioReady = 1;
            }
        }
    }

    dma_channel_initialize(DMA_CHANNEL_toIPU, NULL, 0);
    dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);
    graph_initialize(0, 640, 512, GS_PSM_32, 0, 0);
    info.m_TexAddr = graph_vram_allocate(0, 0, GS_PSM_32, GRAPH_ALIGN_BLOCK);
    if (info.m_TexAddr < 0) goto cleanup;

    q = packet->data;
    q = draw_setup_environment(q, 0, &frame, &z);
    q = draw_clear(q, 0, 0, 0, 640.0f, 512.0f, 0, 0, 0);
    dma_channel_send_normal(DMA_CHANNEL_GIF, packet->data, q - packet->data, 0, 0);

    /* Give the controller time to report a stable state. Poll for up to
     * two seconds so diagnostic button holds can be detected before MPEG.
     * Hold SELECT for a generated 440 Hz tone test, or L1 for the PCM test.
     */
    {
        int poll;
        for (poll = 0; poll < 120 && !audioOnlyTest; ++poll) {
            int padState = padGetState(0, 0);
            if (padState == PAD_STATE_STABLE) {
                struct padButtonStatus buttons;
                if (padRead(0, 0, &buttons) > 0) {
                    if (!(buttons.btns & PAD_SELECT)) {
                        audioOnlyTest = 1;
                        audioToneTest = 1;
                    } else if (!(buttons.btns & PAD_L1)) {
                        /* L1 is the known-working PCM diagnostic control.
                         * Play the generated clean PCM asset, not the soundtrack. */
                        audioOnlyTest = 1;
                        audioFileTest = 1;
                    } else if (!(buttons.btns & PAD_L2)) {
                        /* L2 plays a short sample decoded from the actual opening MP3. */
                        audioOnlyTest = 1;
                        audioSampleTest = 1;
                    } else if (!(buttons.btns & PAD_R1)) {
                        /* R1 plays 15 seconds of the opening. */
                        audioOnlyTest = 1;
                        audio15secTest = 1;
                    } else if (!(buttons.btns & PAD_R2)) {
                        /* R2 plays 30 seconds of the opening. */
                        audioOnlyTest = 1;
                        audio30secTest = 1;
                    } else if (!(buttons.btns & PAD_START)) {
                        /* START plays 60 seconds of the opening. */
                        audioOnlyTest = 1;
                        audio60secTest = 1;
                    }
                }
            }
            if (!audioOnlyTest) DelayThread(16000);
        }
    }

    if (audioOnlyTest && audioReady && audioFile) {
        unsigned char audioChunk[2048];
        int audioBytes;
        if (audioToneTest) {
            /*
             * Diagnostic A: generate a 440 Hz tone in memory.
             * This bypasses the opening PCM file completely. If this sounds
             * clean, the audio driver is working and the PCM asset is suspect.
             */
            int phase = 0;
            int chunkIndex;
            for (chunkIndex = 0; chunkIndex < 130; ++chunkIndex) {
                short *samples = (short *)audioChunk;
                int frameIndex;
                for (frameIndex = 0; frameIndex < 512; ++frameIndex) {
                    int sample;
                    if (phase < 11025) {
                        sample = -8000 + (phase * 16000) / 11025;
                    } else if (phase < 33075) {
                        sample = 8000 - ((phase - 11025) * 16000) / 22050;
                    } else {
                        sample = -8000 + ((phase - 33075) * 16000) / 11025;
                    }
                    samples[frameIndex * 2] = (short)sample;
                    samples[frameIndex * 2 + 1] = (short)sample;
                    phase += 440;
                    if (phase >= 48000) phase -= 44100;
                }
                if (audsrv_wait_audio(sizeof(audioChunk)) != 0 ||
                    audsrv_play_audio((const char *)audioChunk, sizeof(audioChunk)) != sizeof(audioChunk)) {
                    break;
                }
            }
        } else {
            /* Diagnostic B: play the ACTUAL opening soundtrack through the
             * same audio service, but without MPEG video timing. This isolates
             * the PCM asset from synchronization in the normal video loop. */
            fclose(audioFile);
            audioFile = fopen(audio60secTest ? OPENING_60SEC_AUDIO_FILE :
                              (audio30secTest ? OPENING_30SEC_AUDIO_FILE :
                              (audio15secTest ? OPENING_15SEC_AUDIO_FILE :
                              (audioSampleTest ? OPENING_SAMPLE_AUDIO_FILE :
                              (audioFileTest ? OPENING_TEST_AUDIO_FILE : OPENING_AUDIO_FILE)))), "rb");
            if (!audioFile) goto cleanup;
            /* Test the PS2SDK sample's known 22.05 kHz stereo path.
             * This exercises the IOP upsampler rather than native 48 kHz. */
            {
                struct audsrv_fmt_t testFormat;
                testFormat.bits = 16;
                testFormat.freq = 22050;
                testFormat.channels = 2;
                if (audsrv_set_format(&testFormat) != 0) goto cleanup;
            }
            /* Feed complete 16-bit stereo frames in 2048-byte blocks. */
            while ((audioBytes = (int)fread(audioChunk, 1, sizeof(audioChunk), audioFile)) > 0) {
                int offset = 0;
                if ((audioBytes & 3) != 0) {
                    break;
                }
                /* audsrv_play_audio can accept fewer bytes than requested if
                 * the IOP ring buffer changes between wait and enqueue.
                 * Keep sending the remainder instead of ending the test early. */
                while (offset < audioBytes) {
                    int remaining = audioBytes - offset;
                    int sent;
                    if (audsrv_wait_audio(remaining) != 0) {
                        offset = -1;
                        break;
                    }
                    sent = audsrv_play_audio((const char *)audioChunk + offset, remaining);
                    if (sent <= 0) {
                        offset = -1;
                        break;
                    }
                    offset += sent;
                }
                if (offset < 0) {
                    break;
                }
            }
        }
        goto cleanup;
    }

    MPEG_Initialize(SetDMA, NULL, InitCB, &info, &curPTS);
    decoderReady = 1;

    while (!s_OpeningSkip) {
        int state = padGetState(0, 0);
        if (state == PAD_STATE_STABLE) {
            struct padButtonStatus buttons;
            if (padRead(0, 0, &buttons) > 0) {
                int skip = (!(buttons.btns & PAD_START) && (previous & PAD_START)) ||
                           (!(buttons.btns & PAD_TRIANGLE) && (previous & PAD_TRIANGLE));
                previous = buttons.btns;
                if (skip) { s_OpeningSkip = 1; break; }
            }
        }

        if (!MPEG_Picture(info.m_pData, &pts)) {
            break;
        }
        dma_wait_fast();
        dma_channel_send_chain(DMA_CHANNEL_GIF, info.m_XFerPck->data, info.m_XFerPck->qwc, 0, 0);
        graph_wait_vsync();
        graph_wait_vsync();
        dma_channel_send_normal(DMA_CHANNEL_GIF, info.m_DrawPck->data, info.m_DrawPck->qwc, 0, 0);
        if (audioReady && audioFile) {
            /*
             * Stream 22.05 kHz stereo PCM in 40 ms blocks, synchronized
             * with the two-vsync 25 fps video presentation interval.
             * 22,050 frames/sec * 0.040 sec * 4 bytes/frame = 3,528 bytes.
             */
            unsigned char audioChunk[3528];
            int audioBytes = (int)fread(audioChunk, 1, sizeof(audioChunk), audioFile);
            if (audioBytes > 0) {
                int waitResult = audsrv_wait_audio(audioBytes);
                if (waitResult == 0) {
                    int sent = audsrv_play_audio((const char *)audioChunk, audioBytes);
                    if (sent != audioBytes) audioReady = 0;
                } else {
                    audioReady = 0;
                }
            } else if (ferror(audioFile)) {
                audioReady = 0;
            }
        }
    }

cleanup:
    if (fd >= 0) close(fd);
    if (decoderReady) MPEG_Destroy();
    if (audioFile) fclose(audioFile);
    if (audioReady) {
        audsrv_stop_audio();
        audsrv_quit();
    }
    if (s_pMPEGData) { free(s_pMPEGData); s_pMPEGData = NULL; }
    s_pTransferPtr = NULL;
    s_MPEGDataSize = 0;
}

static int SetDMA(void *userdata)
{
    if (!s_pMPEGData || s_pTransferPtr - s_pMPEGData >= s_MPEGDataSize) return 0;
    dma_channel_wait(DMA_CHANNEL_toIPU, 0);
    dma_channel_send_normal(DMA_CHANNEL_toIPU, s_pTransferPtr, 2048 >> 4, 0, 0);
    s_pTransferPtr += 2048;
    return 1;
}

static void *InitCB(void *userdata, MPEGSequenceInfo *apInfo)
{

    int lDataSize        = apInfo->m_Width * apInfo->m_Height * 4;
    char *retVal         = (char *)memalign(64, lDataSize);
    InitCBParam *lpParam = (InitCBParam *)userdata;
    int lMBW             = (apInfo->m_Width) >> 4;
    int lMBH             = (apInfo->m_Height) >> 4;
    int lTBW             = (apInfo->m_Width + 63) >> 6;
    int lTW              = draw_log2(apInfo->m_Width);
    int lTH              = draw_log2(apInfo->m_Height);
    int lX, lY;
    char *lpImg;
    qword_t *q;

    lpParam->m_TexAddr >>= 6;

    lpParam->m_pData = lpImg = retVal;
    lpParam->m_pInfo         = apInfo;
    SyncDCache(retVal, retVal + lDataSize);
    /* This initializes picture transfer packet.      */
    /* Decoded picture is a sequence of 16x16 pixels  */
    /* 'subpictures' (macroblocks) and DMA controller */
    /* will transfer them all at once using source    */
    /* chain transfer mode.                           */
    lpParam->m_XFerPck = packet_init((10 + 12 * lMBW * lMBH) >> 1, PACKET_NORMAL);

    q = lpParam->m_XFerPck->data;

    DMATAG_CNT(q, 3, 0, 0, 0);
    q++;
    PACK_GIFTAG(q, GIF_SET_TAG(2, 0, 0, 0, 0, 1), GIF_REG_AD);
    q++;
    PACK_GIFTAG(q, GS_SET_TRXREG(16, 16), GS_REG_TRXREG);
    q++;
    PACK_GIFTAG(q, GS_SET_BITBLTBUF(0, 0, 0, lpParam->m_TexAddr, lTBW, GS_PSM_32), GS_REG_BITBLTBUF);
    q++;

    for (lY = 0; lY < apInfo->m_Height; lY += 16) {
        for (lX = 0; lX < apInfo->m_Width; lX += 16, lpImg += 1024) {
            DMATAG_CNT(q, 4, 0, 0, 0);
            q++;
            PACK_GIFTAG(q, GIF_SET_TAG(2, 0, 0, 0, 0, 1), GIF_REG_AD);
            q++;
            PACK_GIFTAG(q, GS_SET_TRXPOS(0, 0, lX, lY, 0), GS_REG_TRXPOS);
            q++;
            PACK_GIFTAG(q, GS_SET_TRXDIR(0), GS_REG_TRXDIR);
            q++;
            PACK_GIFTAG(q, GIF_SET_TAG(64, 1, 0, 0, 2, 0), 0);
            q++;
            DMATAG_REF(q, 64, (unsigned)lpImg, 0, 0, 0);
            q++;
        }
    }

    // DMATAG_END(q,0,0,0,0);
    // q++;

    lpParam->m_XFerPck->qwc = q - lpParam->m_XFerPck->data;

    /* This initializes picture drawing packet. Just textrured sprite */
    /* that occupies the whole screen (no aspect ratio is taken into  */
    /* account for simplicity.                                        */
    lpParam->m_DrawPck = packet_init(7, PACKET_NORMAL);
    q                  = lpParam->m_DrawPck->data;
    PACK_GIFTAG(q, GIF_SET_TAG(6, 1, 0, 0, 0, 1), GIF_REG_AD);
    q++;
    PACK_GIFTAG(q, GS_SET_TEX0(lpParam->m_TexAddr, lTBW, GS_PSM_32, lTW, lTH, 1, 1, 0, 0, 0, 0, 0), GS_REG_TEX0_1);
    q++;
    PACK_GIFTAG(q, GS_SET_PRIM(6, 0, 1, 0, 0, 0, 1, 0, 0), GS_REG_PRIM);
    q++;
    PACK_GIFTAG(q, GS_SET_UV(0, 0), GS_REG_UV);
    q++;
    PACK_GIFTAG(q, GS_SET_XYZ((2048 << 4), (2048 << 4), 0), GS_REG_XYZ2);
    q++;
    PACK_GIFTAG(q, GS_SET_UV(apInfo->m_Width << 4, apInfo->m_Height << 4), GS_REG_UV);
    q++;
    PACK_GIFTAG(q, GS_SET_XYZ((640 << 4) + (2048 << 4), (512 << 4) + (2048 << 4), 0), GS_REG_XYZ2);
    q++;

    lpParam->m_DrawPck->qwc = q - lpParam->m_DrawPck->data;

    return retVal;
}
