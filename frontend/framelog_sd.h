/* framelog_sd.h (v12) - registro compacto en sdmc:/3ds/pokeplat/frames.txt
 *
 * Se incluye desde frontend/main_3ds.c justo despues de la definicion de gPortFrameLog. Tiempos en ms.
 * Antes (v11) escribia una fila de CSV por cada frame lento: miles de lineas. Ahora acumula en memoria y
 * escribe, en cada pulsacion de SELECT+R (flanco de subida), un bloque pequeno (~1-2 KB):
 *  - "# resumen": totales acumulados desde el arranque (como antes: los tramos salen por diferencia).
 *  - "# tramo": desde la pulsacion anterior: frames, histograma del tiempo de frame (ms:cuenta; 16-17 ms es
 *    60 fps, 33 = un vblank perdido), histograma de busy, media de las columnas de los frames pesados
 *    (busy > 25 ms) y los picos (busy > 50 ms) uno por linea, con su causa (fs, compose, raster, texturas).
 *  - Con -DSDLOG_ROWS ademas vuelve la fila CSV por frame >25 ms (como la v11). */
#ifndef FRAMELOG_SD_H
#define FRAMELOG_SD_H

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "ntr_gecnt.h"

#ifndef SDLOG_PATH
#define SDLOG_PATH "sdmc:/3ds/pokeplat/frames.txt"
#endif
#define SDLOG_THRESH 2500 /* unidades de 10 us: 25 ms de busy */
#define SDLOG_SPIKE 5000 /* 50 ms */
#define SDLOG_HIST 100 /* cubos de 1 ms (el ultimo suma todo lo que pase) */
#define SDLOG_SPIKEBUF 4096

extern u64 gNtrSpuTicks;
extern u64 gPortWaitAheadTk, gPortWaitBehindTk, gPortDrawUs, gPortProcUs;
extern u32 gPortAheadFrames;
extern char gNtrFsSlowPath[24][48];
extern u32 gNtrFsSlowVal[24][5], gNtrFsSlowCount;
extern u32 gNtrFsPrefetched, gNtrFsPrefetchStop, gNtrFsPrefetchCount, gNtrFsPrefetchWhy, gNtrFsCacheKB;
extern bool Gpu2D_UsedSoftware(int engine);
extern const char *gNtrComposeFallback;
extern u64 gPortComposeEndTk[2];
extern u32 gPortChangedAny[2], gPortChangedBg[2][4];
extern u32 gPortObjFrames[2], gPortObjSameOam[2], gPortObjSameAll[2];
static u32 sLastObj[2][3];
extern u32 gPortExtKey[24], gPortExtCnt[24];
extern u32 gPortEdgeKey[48], gPortEdgeCnt[48];
extern u32 gNtrFsPieceKB, gNtrFsReadKB, gNtrFsProbeUs;
extern u32 gNtrFsHostReads, gNtrFsHostBytes;
static u32 sLastHR, sLastHB, sLastTr;
extern char gNtrFsTrPath[200][32];
extern u32 gNtrFsTrVal[200][4], gNtrFsTrCount;
extern u32 gNtrFsRangeBytes;
extern u16 gPortWinRow[2][32];
extern u32 gPortWinRowN;
extern u64 gNtrExtTicks[4];
static u64 sLastExt[4];
static u32 sCrossN[4], sCrossHeavy[4];
static u64 sCrossBusy[4];
static u32 sPrevAny[2];
extern u32 gPortKeyWhy[2][4][5];
static u32 sLastWhy[2][4][5];
extern u32 gPortPlttBank[2][16];
static u32 sLastBank[2][16];
extern u32 gPortVofs[2][4][8][2];
extern u64 gPortBeginTk[7];
static u64 sLastBegin[7];
extern u32 gNtrWvrStartups, gNtrWvrTerminates, gNtrWvrActive;
extern u64 gPortFinTk[5];
extern int gPortWorkerOn;
extern int CommSys_IsInitialized(void), CommManager_IsConnectedToWifi(void), CommServerClient_IsInitialized(void);
extern int CommManager_GetCommType(void), WirelessDriver_Initialized(void);
static uint32_t sGcLast[GC_N];
static u64 sSpuLast, sSpuTotal;
static u32 sFramesSeen, sOver25, sOver34, sOver50;
static u64 sSumFrame, sSumBusy, sSumGeo, sSumRaster; /* unidades de 10 us */
static int sPrevHold, sSdLogStarted;

/* Del tramo (desde la pulsacion anterior). */
static u32 sSegFrames, sHistFrame[SDLOG_HIST], sHistBusy[SDLOG_HIST];
static u32 sHeavyN;
/* Composicion 2D en CPU (en el tramo): frames por motor, motivo y compose medio con CPU y con GPU. */
enum { CW_DISPLAY, CW_BRIGHT, CW_PASSES, CW_OTHER, CW_N };
static u32 sSwFrames[2], sSwReason[CW_N], sComposeCpuN, sComposeGpuN;
static u64 sComposeCpuSum, sComposeGpuSum; /* unidades de 10 us */
static u64 sLastCeTk[2]; /* instantaneas del inicio del tramo */
static u32 sLastChAny[2], sLastChBg[2][4];
static u64 sLastFin[5], sFinAll[5], sFinHeavy[5]; /* ticks: del tramo y de los frames pesados */
static u64 sStageAll[4], sStageHeavy[4]; /* etapas 2D (bg, obj, pases, ext), unidades de 10 us */
enum { HV_BUSY, HV_GAME, HV_RENDER, HV_FLUSH, HV_GEO, HV_RASTER, HV_FS, HV_COMPOSE, HV_DRAW2D, HV_PRESENT, HV_VERTS, HV_POLYIN, HV_POLYOUT, HV_LIGHTS, HV_N };
static u64 sHeavy[HV_N]; /* sumas: tiempos en unidades de 10 us, el resto en cuentas */
static char sSpikeBuf[SDLOG_SPIKEBUF];
static u32 sSpikeLen, sSpikeCount;
#ifdef SDLOG_ROWS
static char sRowBuf[65536];
static u32 sRowLen;
#endif

static void SdLogHist(char *dst, size_t room, const u32 *h)
{
    size_t n = 0;
    dst[0] = 0;
    for (int k = 0; k < SDLOG_HIST; k++) {
        if (h[k] != 0 && n + 16 < room) {
            n += (size_t)snprintf(dst + n, room - n, " %d:%lu", k, (unsigned long)h[k]);
        }
    }
}

static void SdLogFlush(int summary)
{
    FILE *f = fopen(SDLOG_PATH, "ab");
    if (f == NULL) {
        return;
    }
    if (!sSdLogStarted) {
        const char *h = "# frames.txt v17: '# resumen' = totales desde el arranque; '# tramo' = desde la pulsacion anterior.\n"
                        "# tiempos en ms; hist_* = ms:cuenta; pesados = frames con busy > 25 ms (medias por frame).\n";
        fwrite(h, 1, strlen(h), f);
        sSdLogStarted = 1;
    }
    char line[1200];
    int l;
    if (summary) {
        l = snprintf(line, sizeof(line), "# resumen: frames=%lu busy>25ms=%lu busy>34ms=%lu busy>50ms=%lu spu_ms=%lu frame_ms=%lu busy_ms=%lu geo_ms=%lu raster_ms=%lu wait_ahead_ms=%lu wait_behind_ms=%lu ahead_frames=%lu draw_ms=%lu proc_ms=%lu\n",
            (unsigned long)sFramesSeen, (unsigned long)sOver25, (unsigned long)sOver34, (unsigned long)sOver50,
            (unsigned long)(sSpuTotal / 100), (unsigned long)(sSumFrame / 100), (unsigned long)(sSumBusy / 100),
            (unsigned long)(sSumGeo / 100), (unsigned long)(sSumRaster / 100),
            (unsigned long)(gPortWaitAheadTk * 1000ull / SYSCLOCK_ARM11), (unsigned long)(gPortWaitBehindTk * 1000ull / SYSCLOCK_ARM11),
            (unsigned long)gPortAheadFrames, (unsigned long)(gPortDrawUs / 1000), (unsigned long)(gPortProcUs / 1000));
        if (l > 0 && l < (int)sizeof(line)) {
            fwrite(line, 1, (size_t)l, f);
        }
        l = snprintf(line, sizeof(line), "# tramo: frames=%lu\n", (unsigned long)sSegFrames);
        fwrite(line, 1, (size_t)l, f);
        char hist[SDLOG_HIST * 12];
        SdLogHist(hist, sizeof(hist), sHistFrame);
        fputs("# hist_frame_ms:", f);
        fputs(hist, f);
        fputs("\n", f);
        SdLogHist(hist, sizeof(hist), sHistBusy);
        fputs("# hist_busy_ms:", f);
        fputs(hist, f);
        fputs("\n", f);
        if (sHeavyN > 0) {
            double n = (double)sHeavyN;
            #define HVT(k) ((double)sHeavy[k] / 100.0 / n)
            #define HVC(k) ((double)sHeavy[k] / n)
            l = snprintf(line, sizeof(line),
                "# pesados: n=%lu busy=%.2f game=%.2f render=%.2f flush=%.2f geo=%.2f raster=%.2f fs=%.2f compose=%.2f draw2d=%.2f present=%.2f verts=%.0f poly_in=%.0f poly_out=%.0f lights=%.0f\n",
                (unsigned long)sHeavyN, HVT(HV_BUSY), HVT(HV_GAME), HVT(HV_RENDER), HVT(HV_FLUSH), HVT(HV_GEO), HVT(HV_RASTER),
                HVT(HV_FS), HVT(HV_COMPOSE), HVT(HV_DRAW2D), HVT(HV_PRESENT), HVC(HV_VERTS), HVC(HV_POLYIN), HVC(HV_POLYOUT), HVC(HV_LIGHTS));
            #undef HVT
            #undef HVC
        } else {
            l = snprintf(line, sizeof(line), "# pesados: n=0\n");
        }
        fwrite(line, 1, (size_t)l, f);
        l = snprintf(line, sizeof(line),
            "# compose_cpu: frames_main=%lu frames_sub=%lu | motivo: display_mode=%lu brillo=%lu pases=%lu otro=%lu | compose_ms medio: cpu=%.2f (n=%lu) gpu=%.2f (n=%lu)\n",
            (unsigned long)sSwFrames[0], (unsigned long)sSwFrames[1], (unsigned long)sSwReason[CW_DISPLAY],
            (unsigned long)sSwReason[CW_BRIGHT], (unsigned long)sSwReason[CW_PASSES], (unsigned long)sSwReason[CW_OTHER],
            sComposeCpuN ? (double)sComposeCpuSum / 100.0 / (double)sComposeCpuN : 0.0, (unsigned long)sComposeCpuN,
            sComposeGpuN ? (double)sComposeGpuSum / 100.0 / (double)sComposeGpuN : 0.0, (unsigned long)sComposeGpuN);
        fwrite(line, 1, (size_t)l, f);
        for (int e = 0; e < 2; e++) {
            u64 ce = gPortComposeEndTk[e] - sLastCeTk[e];
            l = snprintf(line, sizeof(line),
                "# capas_2d: motor%d: frames_con_fondos_repintados=%lu/%lu bg0=%lu bg1=%lu bg2=%lu bg3=%lu composeEnd_ms_por_frame=%.2f\n", e,
                (unsigned long)(gPortChangedAny[e] - sLastChAny[e]), (unsigned long)sSegFrames,
                (unsigned long)(gPortChangedBg[e][0] - sLastChBg[e][0]), (unsigned long)(gPortChangedBg[e][1] - sLastChBg[e][1]),
                (unsigned long)(gPortChangedBg[e][2] - sLastChBg[e][2]), (unsigned long)(gPortChangedBg[e][3] - sLastChBg[e][3]),
                sSegFrames ? (double)ce * 1000.0 / (double)SYSCLOCK_ARM11 / (double)sSegFrames : 0.0);
            fwrite(line, 1, (size_t)l, f);
        }
        l = snprintf(line, sizeof(line), "# inalambrico: arranques=%lu apagados=%lu activo=%lu (acumulado desde el arranque)\n",
            (unsigned long)gNtrWvrStartups, (unsigned long)gNtrWvrTerminates, (unsigned long)gNtrWvrActive);
        fwrite(line, 1, (size_t)l, f);
        {
            #define FINMS(a, k) ((double)(a)[k] * 1000.0 / (double)SYSCLOCK_ARM11)
            double nf = sSegFrames ? (double)sSegFrames : 1.0, nh = sHeavyN ? (double)sHeavyN : 1.0;
            l = snprintf(line, sizeof(line),
                "# pantallas_ms: por frame: begin=%.2f work1=%.2f espera_hilo=%.2f cierre=%.2f late=%.2f | en frames pesados: begin=%.2f work1=%.2f espera_hilo=%.2f cierre=%.2f late=%.2f\n",
                FINMS(sFinAll, 4) / nf, FINMS(sFinAll, 0) / nf, FINMS(sFinAll, 1) / nf, FINMS(sFinAll, 2) / nf, FINMS(sFinAll, 3) / nf,
                FINMS(sFinHeavy, 4) / nh, FINMS(sFinHeavy, 0) / nh, FINMS(sFinHeavy, 1) / nh, FINMS(sFinHeavy, 2) / nh, FINMS(sFinHeavy, 3) / nh);
            #undef FINMS
            fwrite(line, 1, (size_t)l, f);
        }
        {
            double nf = sSegFrames ? (double)sSegFrames : 1.0, nh = sHeavyN ? (double)sHeavyN : 1.0;
            l = snprintf(line, sizeof(line),
                "# etapas_2d_ms: por frame: bg=%.2f obj=%.2f pases=%.2f ext=%.2f | en frames pesados: bg=%.2f obj=%.2f pases=%.2f ext=%.2f (suma de motores e hilos)\n",
                (double)sStageAll[0] / 100.0 / nf, (double)sStageAll[1] / 100.0 / nf, (double)sStageAll[2] / 100.0 / nf, (double)sStageAll[3] / 100.0 / nf,
                (double)sStageHeavy[0] / 100.0 / nh, (double)sStageHeavy[1] / 100.0 / nh, (double)sStageHeavy[2] / 100.0 / nh, (double)sStageHeavy[3] / 100.0 / nh);
            fwrite(line, 1, (size_t)l, f);
            l = snprintf(line, sizeof(line), "# comunicacion_ahora: driver=%d comm_sys=%d wifi=%d serverclient=%d tipo=%d\n",
                WirelessDriver_Initialized(), CommSys_IsInitialized(), CommManager_IsConnectedToWifi(), CommServerClient_IsInitialized(),
                CommManager_GetCommType());
            fwrite(line, 1, (size_t)l, f);
        }
        l = snprintf(line, sizeof(line),
            "# sprites_iguales: motor0: frames=%lu oam_igual=%lu oam+paleta_igual=%lu | motor1: frames=%lu oam_igual=%lu oam+paleta_igual=%lu (tramo)\n",
            (unsigned long)(gPortObjFrames[0] - sLastObj[0][0]), (unsigned long)(gPortObjSameOam[0] - sLastObj[0][1]),
            (unsigned long)(gPortObjSameAll[0] - sLastObj[0][2]), (unsigned long)(gPortObjFrames[1] - sLastObj[1][0]),
            (unsigned long)(gPortObjSameOam[1] - sLastObj[1][1]), (unsigned long)(gPortObjSameAll[1] - sLastObj[1][2]));
        fwrite(line, 1, (size_t)l, f);
        for (int ke = 0; ke < 2; ke++) {
            for (int kb = 0; kb < 4; kb++) {
                u32 w[5], tot = 0;
                for (int i = 0; i < 5; i++) {
                    w[i] = gPortKeyWhy[ke][kb][i] - sLastWhy[ke][kb][i];
                    tot += i < 4 ? w[i] : 0;
                }
                if (tot) {
                    l = snprintf(line, sizeof(line), "# causa_repintado: motor%d bg%d: regs=%lu (de ellas vofs=%lu) mapa=%lu tiles=%lu paleta=%lu (tramo)\n", ke, kb,
                        (unsigned long)w[0], (unsigned long)w[4], (unsigned long)w[1], (unsigned long)w[2], (unsigned long)w[3]);
                    fwrite(line, 1, (size_t)l, f);
                }
            }
        }
        for (int ke = 0; ke < 2; ke++) {
            int n = snprintf(line, sizeof(line), "# paleta_bancos: motor%d (frames con cambio, tramo):", ke);
            for (int b = 0; b < 16; b++) {
                unsigned long d = (unsigned long)(gPortPlttBank[ke][b] - sLastBank[ke][b]);
                if (d) {
                    n += snprintf(line + n, sizeof(line) - (size_t)n, " b%d=%lu", b, d);
                }
            }
            line[n++] = '\n';
            fwrite(line, 1, (size_t)n, f);
        }
        for (int ke = 0; ke < 2; ke++) {
            int n = snprintf(line, sizeof(line), "# vofs_hist: motor%d:", ke);
            for (int kb = 0; kb < 4; kb++) {
                n += snprintf(line + n, sizeof(line) - (size_t)n, " bg%d[", kb);
                for (int i = 0; i < 8; i++) {
                    if (gPortVofs[ke][kb][i][1]) {
                        n += snprintf(line + n, sizeof(line) - (size_t)n, " %lu=%lu", (unsigned long)gPortVofs[ke][kb][i][0], (unsigned long)gPortVofs[ke][kb][i][1]);
                    }
                }
                n += snprintf(line + n, sizeof(line) - (size_t)n, " ]");
                if (n > (int)sizeof(line) - 4) {
                    n = (int)sizeof(line) - 4;
                }
            }
            line[n++] = '\n';
            fwrite(line, 1, (size_t)n, f);
        }
        {
            double d[7], nfr = sSegFrames ? (double)sSegFrames : 1.0;
            for (int k = 0; k < 7; k++) {
                d[k] = (double)(gPortBeginTk[k] - sLastBegin[k]) / nfr;
            }
            l = snprintf(line, sizeof(line),
                "# begin_partes (ticks NtrHost por frame, 2 motores): total=%.0f snapshot=%.0f diag_paleta_vofs=%.0f trackscroll=%.0f findsprites=%.0f diag_hash_obj=%.0f layerkey=%.0f\n",
                d[0], d[1], d[2], d[3], d[4], d[5], d[6]);
            fwrite(line, 1, (size_t)l, f);
        }
        {
            static const char *nm[4] = { "ninguno", "solo_motor0", "solo_motor1", "ambos" };
            int n = snprintf(line, sizeof(line), "# cruce_repintado (frames, busy medio ms, pesados):");
            for (int k = 0; k < 4; k++) {
                double mb = sCrossN[k] ? (double)sCrossBusy[k] / 100.0 / (double)sCrossN[k] : 0.0;
                n += snprintf(line + n, sizeof(line) - (size_t)n, " %s: n=%lu busy=%.2f pesados=%lu |", nm[k],
                    (unsigned long)sCrossN[k], mb, (unsigned long)sCrossHeavy[k]);
            }
            line[n++] = '\n';
            fwrite(line, 1, (size_t)n, f);
        }
        {
            double nfr = sSegFrames ? (double)sSegFrames : 1.0, m[4];
            for (int k = 0; k < 4; k++) {
                m[k] = (double)(gNtrExtTicks[k] - sLastExt[k]) / 268112.0 / nfr;
            }
            l = snprintf(line, sizeof(line),
                "# ext_partes_ms (por frame, 2 motores): busqueda_columna=%.2f columnas_laterales=%.2f filas_vert=%.2f regiones_pases=%.2f\n",
                m[0], m[1], m[2], m[3]);
            fwrite(line, 1, (size_t)l, f);
        }
        for (int k = 0; k < 24; k++) {
            if (gPortExtCnt[k] == 0) {
                continue;
            }
            u32 q = gPortExtKey[k];
            l = snprintf(line, sizeof(line),
                "# ext_modos: motor%u bg%u scrollX=%u scrollY=%u izq=%u der=%u dec=%u%u cache=%u hofs!=0:%u s1=%u frames=%lu (modo 0=estirar 1=continuar mapa 2=nada)\n",
                q & 1, (q >> 1) & 3, (q >> 3) & 1, (q >> 4) & 1, (q >> 5) & 3, (q >> 7) & 3, (q >> 9) & 1, (q >> 10) & 1, (q >> 11) & 1,
                (q >> 12) & 1, q >> 16, (unsigned long)gPortExtCnt[k]);
            fwrite(line, 1, (size_t)l, f);
        }
        for (int k = 0; k < 48; k++) {
            if (gPortEdgeCnt[k] == 0) {
                continue;
            }
            u32 q = gPortEdgeKey[k];
            l = snprintf(line, sizeof(line),
                "# borde: motor%u bg%u lado%u fondo=%u scrollX=%u opaco=%u ambos=%u filas=%u-%u frames=%lu (cubos de 8 filas; 31=vacio)\n",
                q & 1, (q >> 1) & 3, (q >> 3) & 1, (q >> 4) & 1, (q >> 5) & 1, (q >> 6) & 31, (q >> 11) & 31, (q >> 16) & 31, (q >> 21) & 31,
                (unsigned long)gPortEdgeCnt[k]);
            fwrite(line, 1, (size_t)l, f);
        }
        if (gPortWinRowN != 0) {
            for (int ri = 0; ri < 2; ri++) {
                int n = snprintf(line, sizeof(line), "# ventana_fila%d (motor0 bg1, 5551; 24 izq | 8 der):", ri == 0 ? 150 : 170);
                for (int i = 0; i < 32; i++) {
                    n += snprintf(line + n, sizeof(line) - (size_t)n, "%s%04x", i == 24 ? " |" : " ", gPortWinRow[ri][i]);
                }
                line[n++] = '\n';
                fwrite(line, 1, (size_t)n, f);
            }
            gPortWinRowN = 0;
        }
        l = snprintf(line, sizeof(line), "# fs_lecturas: peticiones_a_la_SD=%lu KB=%lu (tramo)\n", (unsigned long)(gNtrFsHostReads - sLastHR),
            (unsigned long)((gNtrFsHostBytes - sLastHB) / 1024));
        fwrite(line, 1, (size_t)l, f);
        {
            u32 nt = gNtrFsTrCount - sLastTr;
            nt = nt > 200 ? 200 : nt;
            for (u32 j = 0; j < nt; j++) {
                u32 k = (gNtrFsTrCount - nt + j) % 200;
                l = snprintf(line, sizeof(line), "fs_traza %s pos=%lu pedido=%lu SD=%lu us=%lu\n", gNtrFsTrPath[k],
                    (unsigned long)gNtrFsTrVal[k][0], (unsigned long)gNtrFsTrVal[k][1], (unsigned long)gNtrFsTrVal[k][2],
                    (unsigned long)gNtrFsTrVal[k][3]);
                fwrite(line, 1, (size_t)l, f);
            }
        }
        l = snprintf(line, sizeof(line), "# fs_rangos: precargados=%luKB (acumulado)\n", (unsigned long)(gNtrFsRangeBytes / 1024));
        fwrite(line, 1, (size_t)l, f);
        l = snprintf(line, sizeof(line), "# fs_modo: trozo_cache=%luKB lectura_directa=%luKB sonda_4KB=%luus\n", (unsigned long)gNtrFsPieceKB,
            (unsigned long)gNtrFsReadKB, (unsigned long)gNtrFsProbeUs);
        fwrite(line, 1, (size_t)l, f);
        l = snprintf(line, sizeof(line), "# hilo_2d: activo=%d (1 = hilo auxiliar de composicion en marcha)\n", gPortWorkerOn);
        fwrite(line, 1, (size_t)l, f);
        l = snprintf(line, sizeof(line), "# picos(busy>50ms): n=%lu (filas: frame_no frame busy game geo raster fs compose draw2d tex_decodes ktexels)\n", (unsigned long)sSpikeCount);
        fwrite(line, 1, (size_t)l, f);
        if (sSpikeLen > 0) {
            fwrite(sSpikeBuf, 1, sSpikeLen, f);
        }
        l = snprintf(line, sizeof(line), "# fs: lecturas_lentas(>20ms)=%lu | precarga: leido=%lu KB cache=%lu KB parada_en=%lu/%lu motivo=%lu (0 sigue,1 fin de lista,2 presupuesto,3 sin bloque)\n",
            (unsigned long)gNtrFsSlowCount, (unsigned long)(gNtrFsPrefetched / 1024), (unsigned long)gNtrFsCacheKB,
            (unsigned long)gNtrFsPrefetchStop, (unsigned long)gNtrFsPrefetchCount, (unsigned long)gNtrFsPrefetchWhy);
        fwrite(line, 1, (size_t)l, f);
        for (u32 k = 0; k < gNtrFsSlowCount && k < 24; k++) {
            l = snprintf(line, sizeof(line), "fs_lenta %s pos=%lu pedido=%lu leido_SD=%lu espera=%lu.%lu ms lectura=%lu.%lu ms\n", gNtrFsSlowPath[k],
                (unsigned long)gNtrFsSlowVal[k][0], (unsigned long)gNtrFsSlowVal[k][1], (unsigned long)gNtrFsSlowVal[k][2],
                (unsigned long)(gNtrFsSlowVal[k][3] / 10), (unsigned long)(gNtrFsSlowVal[k][3] % 10),
                (unsigned long)(gNtrFsSlowVal[k][4] / 10), (unsigned long)(gNtrFsSlowVal[k][4] % 10));
            fwrite(line, 1, (size_t)l, f);
        }
        gNtrFsSlowCount = 0;
    }
#ifdef SDLOG_ROWS
    if (sRowLen > 0) {
        fwrite(sRowBuf, 1, sRowLen, f);
        sRowLen = 0;
    }
#endif
    fclose(f);
    /* Un tramo nuevo. */
    sSegFrames = 0;
    sHeavyN = 0;
    sSpikeLen = 0;
    sSpikeCount = 0;
    memset(sHistFrame, 0, sizeof(sHistFrame));
    memset(sHistBusy, 0, sizeof(sHistBusy));
    memset(sHeavy, 0, sizeof(sHeavy));
    memset(sSwFrames, 0, sizeof(sSwFrames));
    memset(sSwReason, 0, sizeof(sSwReason));
    sComposeCpuN = sComposeGpuN = 0;
    sComposeCpuSum = sComposeGpuSum = 0;
    for (int e = 0; e < 2; e++) {
        sLastCeTk[e] = gPortComposeEndTk[e];
        sLastChAny[e] = gPortChangedAny[e];
        sLastObj[e][0] = gPortObjFrames[e];
        sLastObj[e][1] = gPortObjSameOam[e];
        sLastObj[e][2] = gPortObjSameAll[e];
        sLastHR = gNtrFsHostReads;
        sLastHB = gNtrFsHostBytes;
        sLastTr = gNtrFsTrCount;
        memset(gPortExtKey, 0, sizeof(gPortExtKey));
        memset(gPortEdgeKey, 0, sizeof(gPortEdgeKey));
        memset(gPortEdgeCnt, 0, sizeof(gPortEdgeCnt));
        memset(gPortExtCnt, 0, sizeof(gPortExtCnt));
        for (int k = 0; k < 4; k++) {
            sLastExt[k] = gNtrExtTicks[k];
        }
        for (int k = 0; k < 7; k++) {
            sLastBegin[k] = gPortBeginTk[k];
        }
        memset(gPortVofs[e], 0, sizeof(gPortVofs[e]));
        for (int b = 0; b < 16; b++) {
            sLastBank[e][b] = gPortPlttBank[e][b];
        }
        for (int kb = 0; kb < 4; kb++) {
            for (int i = 0; i < 5; i++) {
                sLastWhy[e][kb][i] = gPortKeyWhy[e][kb][i];
            }
        }
        for (int b = 0; b < 4; b++) {
            sLastChBg[e][b] = gPortChangedBg[e][b];
        }
    }
    memset(sFinAll, 0, sizeof(sFinAll));
    memset(sFinHeavy, 0, sizeof(sFinHeavy));
    memset(sStageAll, 0, sizeof(sStageAll));
    memset(sStageHeavy, 0, sizeof(sStageHeavy));
    memset(sCrossN, 0, sizeof(sCrossN));
    memset(sCrossBusy, 0, sizeof(sCrossBusy));
    memset(sCrossHeavy, 0, sizeof(sCrossHeavy));
}

static u32 SdLogBucket(u32 v10us)
{
    u32 ms = v10us / 100;
    return ms >= SDLOG_HIST ? SDLOG_HIST - 1 : ms;
}

static void SdLogAdd(u32 i)
{
    u32 n = gPortFrameLog.count;
    unsigned long gc[GC_N];
    for (int k = 0; k < GC_N; k++) {
        gc[k] = (unsigned long)(gNtrGeCnt[k] - sGcLast[k]);
        sGcLast[k] = gNtrGeCnt[k];
    }
    u64 spuNow = gNtrSpuTicks;
    u32 spu = (u32)((spuNow - sSpuLast) * 100000ull / SYSCLOCK_ARM11); /* en unidades de 10 us */
    sSpuLast = spuNow;
    sSpuTotal += spu;
    sFramesSeen++;
    sSegFrames++;
    u32 busy = gPortFrameLog.busy[i];
    {
        u32 a0 = gPortChangedAny[0], a1 = gPortChangedAny[1];
        int cc = (a0 != sPrevAny[0] ? 1 : 0) | (a1 != sPrevAny[1] ? 2 : 0);
        sPrevAny[0] = a0;
        sPrevAny[1] = a1;
        sCrossN[cc]++;
        sCrossBusy[cc] += busy;
        sCrossHeavy[cc] += busy > SDLOG_THRESH;
    }
    sSumFrame += gPortFrameLog.frame[i];
    sSumBusy += busy;
    sSumGeo += gPortFrameLog.geo[i];
    sSumRaster += gPortFrameLog.raster[i];
    sHistFrame[SdLogBucket(gPortFrameLog.frame[i])]++;
    sHistBusy[SdLogBucket(busy)]++;
    {
        /* Motor 2D compuesto en CPU este frame; el motivo es el que dejo ntr_render.c (se borra tras leerlo). */
        bool sw0 = Gpu2D_UsedSoftware(0), sw1 = Gpu2D_UsedSoftware(1);
        sSwFrames[0] += sw0;
        sSwFrames[1] += sw1;
        if (sw0 || sw1) {
            const char *why = gNtrComposeFallback;
            int k = CW_OTHER;
            if (why != NULL) {
                if (strcmp(why, "display mode") == 0) {
                    k = CW_DISPLAY;
                } else if (strncmp(why, "brightness", 10) == 0) {
                    k = CW_BRIGHT;
                } else if (strcmp(why, "too many passes") == 0) {
                    k = CW_PASSES;
                }
            }
            sSwReason[k]++;
            sComposeCpuSum += gPortFrameLog.compose[i];
            sComposeCpuN++;
        } else {
            sComposeGpuSum += gPortFrameLog.compose[i];
            sComposeGpuN++;
        }
        gNtrComposeFallback = NULL;
    }
    {
        /* Reparto del tiempo de StartScreens y FinishScreens (main_3ds.c) en este frame. */
        for (int k = 0; k < 5; k++) {
            u64 d = gPortFinTk[k] - sLastFin[k];
            sLastFin[k] = gPortFinTk[k];
            sFinAll[k] += d;
            if (busy > SDLOG_THRESH) {
                sFinHeavy[k] += d;
            }
        }
    }
    for (int k = 0; k < 4; k++) {
        sStageAll[k] += gPortFrameLog.stage[k][i];
        if (busy > SDLOG_THRESH) {
            sStageHeavy[k] += gPortFrameLog.stage[k][i];
        }
    }
    if (busy > 2500) {
        sOver25++;
    }
    if (busy > 3400) {
        sOver34++;
    }
    if (busy > 5000) {
        sOver50++;
    }
    if (busy > SDLOG_THRESH) {
        sHeavyN++;
        sHeavy[HV_BUSY] += busy;
        sHeavy[HV_GAME] += gPortFrameLog.game[i];
        sHeavy[HV_RENDER] += gPortFrameLog.render[i];
        sHeavy[HV_FLUSH] += gPortFrameLog.flush[i];
        sHeavy[HV_GEO] += gPortFrameLog.geo[i];
        sHeavy[HV_RASTER] += gPortFrameLog.raster[i];
        sHeavy[HV_FS] += gPortFrameLog.fs[i];
        sHeavy[HV_COMPOSE] += gPortFrameLog.compose[i];
        sHeavy[HV_DRAW2D] += gPortFrameLog.draw2d[i];
        sHeavy[HV_PRESENT] += gPortFrameLog.present[i];
        sHeavy[HV_VERTS] += gc[GC_VERTS];
        sHeavy[HV_POLYIN] += gc[GC_POLY_IN];
        sHeavy[HV_POLYOUT] += gc[GC_POLY_OUT];
        sHeavy[HV_LIGHTS] += gc[GC_LIGHTS];
    }
    if (busy > SDLOG_SPIKE) {
        sSpikeCount++;
        if (sSpikeLen + 160 < SDLOG_SPIKEBUF) {
            int len = snprintf(sSpikeBuf + sSpikeLen, SDLOG_SPIKEBUF - sSpikeLen,
                "%lu %u.%02u %u.%02u %u.%02u %u.%02u %u.%02u %u.%02u %u.%02u %u.%02u %u %u\n", (unsigned long)n,
                (unsigned)(gPortFrameLog.frame[i] / 100), (unsigned)(gPortFrameLog.frame[i] % 100), (unsigned)(busy / 100), (unsigned)(busy % 100),
                (unsigned)(gPortFrameLog.game[i] / 100), (unsigned)(gPortFrameLog.game[i] % 100),
                (unsigned)(gPortFrameLog.geo[i] / 100), (unsigned)(gPortFrameLog.geo[i] % 100),
                (unsigned)(gPortFrameLog.raster[i] / 100), (unsigned)(gPortFrameLog.raster[i] % 100),
                (unsigned)(gPortFrameLog.fs[i] / 100), (unsigned)(gPortFrameLog.fs[i] % 100),
                (unsigned)(gPortFrameLog.compose[i] / 100), (unsigned)(gPortFrameLog.compose[i] % 100),
                (unsigned)(gPortFrameLog.draw2d[i] / 100), (unsigned)(gPortFrameLog.draw2d[i] % 100),
                (unsigned)gPortFrameLog.tex[0][i], (unsigned)gPortFrameLog.tex[1][i]);
            if (len > 0 && (u32)len < SDLOG_SPIKEBUF - sSpikeLen) {
                sSpikeLen += (u32)len;
            }
        }
    }
#ifdef SDLOG_ROWS
    if (busy > SDLOG_THRESH && sRowLen + 700 < sizeof(sRowBuf)) {
        int len = snprintf(sRowBuf + sRowLen, sizeof(sRowBuf) - sRowLen, "row %lu busy=%u geo=%u raster=%u verts=%lu poly_in=%lu poly_out=%lu spu=%u\n",
            (unsigned long)n, (unsigned)busy, (unsigned)gPortFrameLog.geo[i], (unsigned)gPortFrameLog.raster[i], gc[GC_VERTS], gc[GC_POLY_IN], gc[GC_POLY_OUT], (unsigned)spu);
        if (len > 0) {
            sRowLen += (u32)len;
        }
    }
#endif
    int hold = (hidKeysHeld() & (KEY_SELECT | KEY_R)) == (KEY_SELECT | KEY_R);
    if (hold && !sPrevHold) {
        SdLogFlush(1);
    }
    sPrevHold = hold;
}

#endif /* FRAMELOG_SD_H */
