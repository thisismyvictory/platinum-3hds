/* ntr_gecnt.h - contadores por frame del motor de geometria (solo medicion,
 * no cambian el comportamiento). Se incrementan en ntr_g3.c y los lee
 * frontend/framelog_sd.h, que escribe las diferencias por frame en frames.csv. */
#ifndef NTR_GECNT_H
#define NTR_GECNT_H

#include <stdint.h>

enum {
    GC_FEEDS,       /* llamadas a FeedFifo (bloques/listas que entran) */
    GC_FEEDWORDS,   /* palabras en esas llamadas */
    GC_LISTS,       /* listas (>=128 palabras) que pasan por RunListInView */
    GC_HASHWORDS,   /* palabras recorridas por HashList */
    GC_SCANS,       /* listas escaneadas de nuevo (fallos del cache de 64) */
    GC_SCANWORDS,   /* palabras de esas listas */
    GC_CULLED,      /* listas descartadas enteras por estar fuera de vista */
    GC_NOCULL,      /* listas que no se pueden descartar (cullable = FALSE) */
    GC_CHUNK_SKIP,  /* trozos de lista descartados */
    GC_CHUNK_DRAWN, /* trozos de lista procesados */
    GC_VERTS,       /* vertices enviados a SubmitVertex */
    GC_POLY_IN,     /* poligonos que llegan a EmitPolygon */
    GC_POLY_OUT,    /* poligonos que quedan en la lista para dibujar */
    GC_LIGHTS,      /* normales iluminadas (Light) */
    GC_MTXMUL,      /* multiplicaciones de matriz */
    GC_CMDS,        /* comandos ejecutados en NtrGe_Execute */
    /* Mezclador de audio (ntr_spu.c), contado desde el hilo de audio. */
    GC_SPU_SAMPLES, /* muestras de salida mezcladas (32728 Hz) */
    GC_SPU_CHSAMP,  /* muestras x canales activos (trabajo del bucle Run) */
    GC_SPU_ADV8,    /* avances de muestra del canal: PCM8 */
    GC_SPU_ADV16,   /* ... PCM16 */
    GC_SPU_ADVAD,   /* ... ADPCM */
    GC_SPU_ADVPSG,  /* ... onda cuadrada o ruido */
    GC_SPU_BATCH,   /* llamadas a MixBatch (lotes de hasta 128 muestras) */
    GC_SPU_CAP,     /* muestras procesadas por las unidades de captura (reverb) */
    /* Tiempos dentro de la geometria, en ticks del sistema (268111856 por s; /268112 = ms).
     * t_vert, t_poly y t_light se miden en 1 de cada 4 llamadas y se multiplican por 4. */
    GC_T_HASH,      /* HashList de cada lista */
    GC_T_CULL,      /* PartOutsideView (lista entera y trozos) */
    GC_T_REPLAY,    /* ReplayPart de lo descartado */
    GC_T_DRAW,      /* DecodeBlock de los trozos dibujados */
    GC_T_DEC,       /* DecodeBlock de listas enteras y bloques sueltos */
    GC_T_VERT,      /* SubmitVertex completo (incluye EmitPolygon), estimado */
    GC_T_POLY,      /* EmitPolygon, estimado (esta dentro de t_vert) */
    GC_T_LIGHT,     /* Light, estimado */
    GC_T_EXEC,      /* NtrGe_Execute de comandos que no son vertices ni normales, estimado (perfil) */
    GC_T_TCOORD,    /* TexCoordFromTexCoord en linea, estimado (perfil) */
    GC_T_RSORT,     /* gpu3d Submit: clasificar y ordenar poligonos translucidos (perfil) */
    GC_T_RADD,      /* gpu3d Submit: AddPolygon de todos los poligonos (perfil) */
    GC_T_REVICT,    /* gpu3d Submit: EvictTextures (perfil) */
    GC_N_TEXC,      /* comandos TEXCOORD (perfil) */
    GC_N_COLOR,     /* comandos COLOR (perfil) */
    GC_N_MTXOPS,    /* comandos de matriz (perfil) */
    GC_N_STATE,     /* comandos de estado: atributos, texturas, luces, viewport (perfil) */
    GC_N_BEGIN,     /* BEGIN y END (perfil) */
    GC_D_CLIP,      /* EmitPolygon: descartados, todos los vertices fuera por el mismo lado */
    GC_D_DEG,       /* EmitPolygon: descartados, area cero */
    GC_D_CULL,      /* EmitPolygon: descartados por cara (trasera o delantera) */
    GC_D_FAR,       /* EmitPolygon: descartados, cruzan el plano lejano */
    GC_D_NCLIP,     /* EmitPolygon: menos de 3 vertices tras recortar */
    GC_N
};

extern uint32_t gNtrGeCnt[GC_N];
#define GECNT(k, n) (gNtrGeCnt[(k)] += (uint32_t)(n))

#endif
