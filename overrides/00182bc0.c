/* FldRainUpdate (retail 0x00182bc0): the decomp body, except that the rain columns cover the WIDE view. The rain task sizes its columns once, from the camera
 * viewWindow it reads outside RwCameraBeginUpdate/EndUpdate, where p4gl has restored the retail 4:3 window (src/render/p4gl_camera.c), so at 16:9 and wider the rain
 * stopped at the 4:3 edges. The retail columns keep their retail random draws (RpRandom is shared with the game); the extra columns on both sides, and the drops
 * they use, have a private generator and pool, so the game's random stream is the one of the 4:3 run. At the retail aspect nothing differs. */
extern float p4gl_camera_wide_scale(const void *camera);

s32 FldRainUpdate(u8 *task)
{
    FldRainWork *rainWork;
    static u32 outerSeed = 0x2545F491u;
    s32 retailColumns;
    s32 leftExtra;
    s32 central;
    s32 poolStart;
    s32 poolEnd;
    u32 r;
    extern s32 kwlnGetCamera(void);
    extern RainMatrix *func_003e9700(struct RwFrame *frame);
    extern u32 RpRandom(void);
    extern struct RpAtomic *func_003a2340(s32 count, u32 dataFlags, u32 platformFlags);
    extern struct RwFrame *func_003e9320(void);
    extern struct RpAtomic *RpAtomicSetFrame(struct RpAtomic *atomic, struct RwFrame *frame);
    extern s32 func_003a2950(struct RpAtomic *atomic, enum RpPTankSkyRenderState state, u32 value);
    extern RwTexDictionary *func_003ef6d0(void);
    extern RwTexture *func_003ef650(RwTexDictionary *, const char *);
    extern struct RpMaterial *func_003c42b0(struct RpMaterial *material, RwTexture *texture);
    extern void *memcpy(void *dst, const void *previousMatrix, u32 size);
    extern RainMatrix *func_003e0f80(void);
    extern f32 cosf(f32 angle);
    extern f32 sinf(f32 angle);
    extern void chkmemAllocSiteTag(const void *file, s32 line);
    extern f32 RwV3dNormalize(RainVector *dst, const RainVector *previousMatrix);
    extern RainMatrix *RwMatrixScale(RainMatrix *matrix, const RainVector *scale, enum RwOpCombineType combine);
    extern s32 func_003a2770(struct RpAtomic *atomic, RainLock *lock, u32 dataFlags, enum RpPTankLockFlags lockFlags);
    extern struct RpAtomic *func_003a2920(struct RpAtomic *atomic);
    extern u8 *sdkOtQueueDrawObject(u8 *list, s32 stateId);
    extern void FldRainRenderStateSet(void);
    extern void *(*D_008873F4[])(size_t, size_t, u32);
    extern u8 D_005F1D80[];
    extern u8 D_005F1D10[];
    extern u8 D_005F1D70[];
    extern u8 D_00794420[];
    extern f32 fGpffff815c;
    extern f32 fGpffff8198;
    extern f32 fGpffff841c;
    extern s32 iGpffffb610;
    RainLock matrixLock;
    RainLock colorLock;
    RainVector right;
    RainVector up;
    RainVector at;
    RainVector *cameraPosition;
    uintptr_t allocator;
    u8 *work;
    u8 *camera;
    RainDrop *freeDrop;
    s32 columnIndex;
    s32 timerIndex;
    s32 trailIndex;
    RainMatrix *cameraMatrix;
    s32 dropIndex;
    s32 halfSpacing;
    u32 jitter;
    s32 jitterDirection;

    work = ((KwlnTask *)task)->work;
    rainWork = (FldRainWork *)work;
    if (((FldRainWork *)work)->paused != 0) {
        return 0;
    }
    switch (((FldRainWork *)work)->state) {
    case 0:
    {
        u8 *setupCamera;
        f32 columnsNeeded;
        setupCamera = ((u8 *)(uintptr_t)kwlnGetCamera());
        ((FldRainWork *)work)->viewWindow.bytes = (u8 *)((RwCamera *)setupCamera)->viewWindow;
        ((FldRainWork *)work)->spanX = 2.0f * (((RwCamera *)setupCamera)->viewWindow[0] * ((FldRainWork *)work)->distance);
        ((FldRainWork *)work)->spanY = 2.0f * (((FldRainWork *)work)->viewWindow.window[1] * ((FldRainWork *)work)->distance);
        ((FldRainWork *)work)->origin.x = ((FldRainWork *)work)->viewWindow.window[0] * ((FldRainWork *)work)->distance;
        ((FldRainWork *)work)->origin.y = ((FldRainWork *)work)->viewWindow.window[1] * ((FldRainWork *)work)->distance + ((FldRainWork *)work)->spanY / 2.0f;
        ((FldRainWork *)work)->origin.z = ((FldRainWork *)work)->distance;
        columnsNeeded = ((FldRainWork *)work)->spanX / ((FldRainWork *)work)->spacing;
        ((FldRainWork *)work)->columnCount = (s32)columnsNeeded;
        if (!((((FldRainWork *)work)->spanX / ((FldRainWork *)work)->spacing) <= (f32)MEMBER(s32, work, FldRainWork, columnCount))) {
            rainWork->columnCount = MEMBER(s32, work, FldRainWork, columnCount) + 1;
        }
        rainWork->columnCount = ((FldRainWork *)work)->columnCount + 1;
        /* the retail column count, kept in the work's unused word; the wide view adds columns on both sides */
        retailColumns = rainWork->columnCount;
        {
            f32 wideScale = p4gl_camera_wide_scale(setupCamera);

            if (wideScale > 1.0f) {
                f32 wideNeeded = (2.0f * (((RwCamera *)setupCamera)->viewWindow[0] * wideScale * rainWork->distance)) / rainWork->spacing;
                s32 wideColumns = (s32)wideNeeded;

                if (!(wideNeeded <= (f32)wideColumns)) {
                    wideColumns = wideColumns + 1;
                }
                wideColumns = wideColumns + 1;
                if (wideColumns > retailColumns) {
                    rainWork->columnCount = wideColumns;
                    rainWork->unk60 = retailColumns;
                }
            }
        }
        ((FldRainWork *)work)->dropCount = ((FldRainWork *)work)->columnCount * 8;
        cosf(fGpffff815c);
        /* retail clears unk60 here; it keeps its value 0 unless the wide view added columns, when it holds the retail column count */
        ((FldRainWork *)work)->verticalSpeed = ((FldRainWork *)work)->speed * sinf(fGpffff815c);
        ((FldRainWork *)work)->scale.x = ((FldRainWork *)work)->scale.y = ((FldRainWork *)work)->scale.z = rainWork->spacing;
        chkmemAllocSiteTag(D_005F1D80, 0x9D);
        allocator = (uintptr_t)D_008873F4;
        ((FldRainWork *)work)->drops.bytes = (*(RainAllocate *)allocator)(rainWork->dropCount, 0x10, 0x40000);
        for (columnIndex = 0; columnIndex < rainWork->dropCount; columnIndex++) {
            u8 *dropStorage;
            void *motion;
            chkmemAllocSiteTag(D_005F1D80, 0xA2);
            motion = (*(RainAllocate *)allocator)(((FldRainWork *)work)->trailLength, 8, 0x40000);
            dropStorage = rainWork->drops.bytes + columnIndex * 0x10;
            ((RainDrop *)dropStorage)->motion = motion;
        }
        chkmemAllocSiteTag(D_005F1D80, 0xA6);
        ((FldRainWork *)work)->columnTimers.bytes = (*(RainAllocate *)allocator)(rainWork->columnCount, 4, 0x40000);
        retailColumns = rainWork->unk60 != 0 ? rainWork->unk60 : rainWork->columnCount;
        leftExtra = (rainWork->columnCount - retailColumns) / 2;
        for (timerIndex = 0; timerIndex < rainWork->columnCount; timerIndex++) {
            if (timerIndex >= leftExtra && timerIndex < leftExtra + retailColumns) {
                r = RpRandom();
            } else {
                outerSeed = outerSeed * 1664525u + 1013904223u;
                r = outerSeed >> 8;
            }
            ((s32 *)rainWork->columnTimers.bytes)[timerIndex] = (s32)(r % (u32)((FldRainWork *)work)->spawnInterval);
        }
        ((FldRainWork *)work)->intervalJitter = (s32)(fGpffff8198 * (f32)(u32)((FldRainWork *)work)->spawnInterval);
        if (rainWork->intervalJitter == 0) {
            rainWork->intervalJitter = 1;
        }
        ((FldRainWork *)work)->atomic.atomic = func_003a2340(rainWork->dropCount * ((FldRainWork *)work)->trailLength, 0x2008000A, 0);
        ((FldRainWork *)work)->frame.frame = func_003e9320();
        ((RwFrame *)(rainWork->frame.bytes))->modelling.at.z = 1.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.up.y = 1.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.right.x = 1.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.up.x = 0.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.right.z = 0.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.right.y = 0.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.at.y = 0.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.at.x = 0.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.up.z = 0.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.pos.z = 0.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.pos.y = 0.0f;
        ((RwFrame *)(rainWork->frame.bytes))->modelling.pos.x = 0.0f;
        ((RwFrame *)rainWork->frame.bytes)->modelling.flags |= 0x20003;
        RpAtomicSetFrame(rainWork->atomic.atomic, rainWork->frame.frame);
        /* PTank plugin data sits at a runtime-selected offset in the atomic, not a fixed member. */
        ((RpPTankAtomicExtPrv *)(((u8 **)(rainWork->atomic.bytes + iGpffffb610))[0]))->instanceFlags |= 0x800000;
        ((RpPTankAtomicExtPrv *)(((u8 **)(rainWork->atomic.bytes + iGpffffb610))[0]))->activeCount = 0;
        ((RpPTankAtomicExtPrv *)(((u8 **)(rainWork->atomic.bytes + iGpffffb610))[0]))->unkB4 = 1;
        func_003a2950(rainWork->atomic.atomic, 1, 0x44);
        func_003a2950(rainWork->atomic.atomic, 2, 0x717FB);
        {
            u8 *texture;
            texture = (u8 *)func_003ef650(func_003ef6d0(), (const char *)(D_005F1D10 + ((FldRainWork *)work)->textureIndex * 0x18));
            ((RwTexture *)texture)->filterAddressing = (((RwTexture *)texture)->filterAddressing & ~0xFF) | 2;
            func_003c42b0(*((struct RpAtomic *)rainWork->atomic.bytes)->geometry->materials, (RwTexture *)texture);
            memcpy(((RpPTankAtomicExtPrv *)((u8 **)(rainWork->atomic.bytes + iGpffffb610))[0])->unkE0, D_005F1D70, 0x10);
            ((RpPTankAtomicExtPrv *)(((u8 **)(rainWork->atomic.bytes + iGpffffb610))[0]))->instanceFlags |= 0x80000;
            ((FldRainWork *)work)->matrix.matrix = func_003e0f80();
        }
        ((FldRainWork *)work)->state = ((FldRainWork *)work)->state + 1;
        break;
    }
    case 1:
    {
        camera = ((u8 *)(uintptr_t)kwlnGetCamera());
        cameraMatrix = func_003e9700(((RwFrame *)((RwCamera *)camera)->object.object.parent));
        retailColumns = rainWork->unk60 != 0 ? rainWork->unk60 : rainWork->columnCount;
        leftExtra = (rainWork->columnCount - retailColumns) / 2;
        for (columnIndex = 0; columnIndex < ((FldRainWork *)work)->columnCount; columnIndex++) {
            s32 *columnTimer;
            s32 spawnTimer;
            central = columnIndex >= leftExtra && columnIndex < leftExtra + retailColumns;
            columnTimer = ((FldRainWork *)work)->columnTimers.timers;
            columnTimer += columnIndex;
            spawnTimer = *columnTimer;
            if (spawnTimer <= 0) {
                s32 dropCount;
                s32 candidateIndex;
                freeDrop = NULL;
                candidateIndex = 0;
                dropCount = ((FldRainWork *)work)->dropCount;
                /* the retail columns draw from the retail pool (the first retail columns * 8 drops), the extra ones from the rest */
                poolStart = central ? 0 : retailColumns * 8;
                poolEnd = central ? retailColumns * 8 : dropCount;
                candidateIndex = poolStart;
                while (candidateIndex < poolEnd) {
                    RainDrop *candidate;
                    candidate = ((FldRainWork *)work)->drops.drops;
                    candidate += candidateIndex;
                    if (candidate->active == 0) {
                        freeDrop = candidate;
                        break;
                    }
                    candidateIndex += 1;
                }
                if (freeDrop != NULL) {
                    f32 spacing;
                    halfSpacing = (s32)(((FldRainWork *)work)->spacing / 2.0f);
                    freeDrop->active = 1;
                    if (central) {
                        r = RpRandom();
                    } else {
                        outerSeed = outerSeed * 1664525u + 1013904223u;
                        r = outerSeed >> 8;
                    }
                    freeDrop->count = (s32)(r % (u32)((FldRainWork *)work)->trailLength) + 1;
                    spacing = rainWork->spacing;
                    if (central) {
                        r = RpRandom();
                    } else {
                        outerSeed = outerSeed * 1664525u + 1013904223u;
                        r = outerSeed >> 8;
                    }
                    freeDrop->x = (f32)(columnIndex - leftExtra) * spacing + (f32)(r % (u32)halfSpacing) - spacing / 4.0f;
                }
                if (central) {
                    r = RpRandom();
                } else {
                    outerSeed = outerSeed * 1664525u + 1013904223u;
                    r = outerSeed >> 8;
                }
                jitter = r % (u32)(((FldRainWork *)work)->intervalJitter + 1);
                if (central) {
                    r = RpRandom();
                } else {
                    outerSeed = outerSeed * 1664525u + 1013904223u;
                    r = outerSeed >> 8;
                }
                if ((r & 1) != 0) {
                    jitterDirection = 1;
                } else {
                    jitterDirection = -1;
                }
                ((s32 *)rainWork->columnTimers.bytes)[columnIndex] = ((FldRainWork *)work)->spawnInterval + (s32)(jitter * jitterDirection);
            } else {
                *columnTimer = spawnTimer - 1;
            }
        }
        func_003a2770(((FldRainWork *)work)->atomic.atomic, &matrixLock, 8, 0x40000000);
        func_003a2770(rainWork->atomic.atomic, &colorLock, 2, 0x40000000);
        ((FldRainWork *)work)->particleCount = 0;
        for (dropIndex = 0; dropIndex < ((FldRainWork *)work)->dropCount; dropIndex++) {
            RainDrop *drop;
            drop = MEMBER(RainDrop *, work, FldRainWork, drops.drops);
            if (drop[(u32)dropIndex].active == 0) {
                continue;
            }
            trailIndex = 0;
            if ((MEMBER(RainDrop *, work, FldRainWork, drops.drops))[(u32)dropIndex].count <= 0) {
                continue;
            }
            cameraPosition = &cameraMatrix->pos;
            for (; trailIndex < (((FldRainWork *)work)->drops.drops)[(u32)dropIndex].count; trailIndex++) {

                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->at.z = 1.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->up.y = 1.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->right.x = 1.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->up.x = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->right.z = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->right.y = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->at.y = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->at.x = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->up.z = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.z = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.y = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.x = 0.0f;
                ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->flags |= 0x20003;
                right = cameraMatrix->right;
                up = cameraMatrix->up;
                at = cameraMatrix->at;
                RwV3dNormalize(&right, &right);
                RwV3dNormalize(&up, &up);
                RwV3dNormalize(&at, &at);
                *rainWork->matrix.matrix = *cameraMatrix;
                RwMatrixScale(rainWork->matrix.matrix, &((FldRainWork *)work)->scale, rwCOMBINEPOSTCONCAT);
                if (trailIndex > 0) {
                    u8 *previousMatrix;
                    f32 trailSpacing;
                    previousMatrix = matrixLock.data - matrixLock.stride * trailIndex;
                    (((FldRainWork *)work)->matrix.matrix)->pos = ((RainMatrix *)previousMatrix)->pos;
                    trailSpacing = (f32)trailIndex * 2.0f;
                    up.x = up.x * trailSpacing;
                    up.y = up.y * trailSpacing;
                    up.z = up.z * trailSpacing;
                    ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.x = ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.x + up.x;
                    ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.y = ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.y + up.y;
                    ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.z = ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.z + up.z;
                } else {
                    f32 offsetX;
                    f32 offsetY;
                    offsetX = ((FldRainWork *)work)->origin.x - (rainWork->drops.drops)[(u32)dropIndex].x;
                    right.x = right.x * offsetX;
                    right.y = right.y * offsetX;
                    right.z = right.z * offsetX;
                    offsetY = ((FldRainWork *)work)->origin.y - (((FldRainWork *)work)->drops.drops)[(u32)dropIndex].steps[trailIndex].y;
                    up.x = up.x * offsetY;
                    up.y = up.y * offsetY;
                    up.z = up.z * offsetY;
                    at.x = at.x * ((FldRainWork *)work)->distance;
                    at.y = at.y * ((FldRainWork *)work)->distance;
                    at.z = at.z * ((FldRainWork *)work)->distance;
                    ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.x = at.x + (up.x + (cameraPosition->x + right.x));
                    ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.y = at.y + (up.y + (cameraPosition->y + right.y));
                    ((RainMatrix *)(((FldRainWork *)work)->matrix.bytes))->pos.z = at.z + (up.z + (cameraPosition->z + right.z));
                    {
                        f32 *motion;
                        f32 elapsed;
                        f32 acceleration;
                        motion = (f32 *)((u8 *)(((FldRainWork *)work)->drops.drops)[(u32)dropIndex].motion + trailIndex * 8);
                        elapsed = ((RainMotionStep *)motion)->elapsed;
                        acceleration = ((FldRainWork *)work)->acceleration * elapsed;
                        ((RainMotionStep *)motion)->y = ((RainMotionStep *)motion)->y - (((FldRainWork *)work)->verticalSpeed * elapsed - acceleration * elapsed);
                        motion = (f32 *)((u8 *)(((FldRainWork *)work)->drops.drops)[(u32)dropIndex].motion + trailIndex * 8);
                        ((RainMotionStep *)motion)->elapsed = ((RainMotionStep *)motion)->elapsed + fGpffff841c;
                    }
                }
                *(RainMatrix *)matrixLock.data = *rainWork->matrix.matrix;
                ((RwRGBA *)colorLock.data)->red = 0xFF;
                ((RwRGBA *)colorLock.data)->green = 0xFF;
                ((RwRGBA *)colorLock.data)->blue = 0xFF;
                ((RwRGBA *)colorLock.data)->alpha = (u8)(((FldRainWork *)work)->alpha - trailIndex * 5);
                if ((trailIndex == (rainWork->drops.drops)[(u32)dropIndex].count - 1) && (((RainMatrix *)(rainWork->matrix.bytes))->pos.y < -((FldRainWork *)work)->spacing)) {
                    (rainWork->drops.drops)[(u32)dropIndex].active = 0;
                    for (trailIndex = 0; trailIndex < (MEMBER(RainDrop *, work, FldRainWork, drops.drops))[(u32)dropIndex].count; trailIndex++) {
                        (MEMBER(RainDrop *, work, FldRainWork, drops.drops))[(u32)dropIndex].steps[trailIndex].y = 0.0f;
                        (rainWork->drops.drops)[(u32)dropIndex].steps[trailIndex].elapsed = 0.0f;
                    }
                }
                matrixLock.data += matrixLock.stride;
                colorLock.data += colorLock.stride;
                rainWork->particleCount = rainWork->particleCount + 1;
            }
        }
        {
            u8 *plugin;
            /* Runtime-selected PTank plugin slot, not a fixed atomic member. */
            plugin = ((u8 **)(((FldRainWork *)work)->atomic.bytes + iGpffffb610))[0];
            ((RpPTankAtomicExtPrv *)(plugin))->instanceFlags |= 0x800000;
            ((RpPTankAtomicExtPrv *)(((u8 **)(((FldRainWork *)work)->atomic.bytes + iGpffffb610))[0]))->activeCount = rainWork->particleCount;
        }
        func_003a2920(((FldRainWork *)work)->atomic.atomic);
        {
            u8 *drawNode;
            drawNode = sdkOtQueueDrawObject(D_00794420, rainWork->atomic.handle);
            ((PrimQueueNode *)drawNode)->callback = FldRainRenderStateSet;
            ((PrimQueueNode *)drawNode)->argument.handle = 0;
        }
        break;
    }
    default:
        break;
    }
    return 0;
}
