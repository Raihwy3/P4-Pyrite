/* MT_Scene_UpdateCameraResource (retail 0x0026c310): the decomp body, except that the field of view goes through p4gl_scene_fov (event cameras in the wide picture). */
extern f32 p4gl_scene_fov(f32 fov);

void MT_Scene_UpdateCameraResource(u8 *resource)
{
    ResrcHeader *cameraResource;
    typedef struct SceneCameraMatrix {
        RwV3d right;
        u32 flags;
        RwV3d up;
        u32 pad1;
        RwV3d at;
        u32 pad2;
        RwV3d pos;
        u32 pad3;
    } SceneCameraMatrix;
    typedef struct SceneCameraLocals {
        u64 leadingPad;
        union {
            u64 raw;
            struct {
                f32 x;
                f32 y;
            } value;
        } axis;
        union {
            f32 axisZ;
            u64 scratchPad;
        } overlap;
        f32 scratch[6];
        f32 vec2[4];
        f32 vec1[4];
        f32 vec0[4];
        f32 outv[4];
    } SceneCameraLocals;
    u8 *scene;
    s32 model;
    s32 result;
    SceneCameraMatrix *matrix;
    SceneCameraLocals locals;
    f32 fc;
    f32 fb;
    f32 fa;
    f32 axisY;
    f32 axisZ;
    f32 axisX;

    scene = kwlnGetCamera();

    {
        u64 xy = *(u64 *)D_0063B160_abs;
        f32 z = ((SceneVecBits *)D_0063B160_abs)->z;
        *(u64 *)locals.vec0 = xy;
        locals.vec0[2] = z;
    }
    {
        u64 xy = *(u64 *)D_0063B170_abs;
        f32 z = ((SceneVecBits *)D_0063B170_abs)->z;
        *(u64 *)locals.vec1 = xy;
        locals.vec1[2] = z;
    }
    {
        u64 xy = *(u64 *)D_0063B180_abs;
        f32 z = ((SceneVecBits *)D_0063B180_abs)->z;
        *(u64 *)locals.vec2 = xy;
        locals.vec2[2] = z;
    }

    model = ((KwlnView *)scene)->camera;
    if (((resource == NULL) || (scene == NULL)) || (model == 0)) {
        return;
    }

    MT_Scene_GetResAnchor(locals.outv, resource, 0.0f);
    fb = locals.outv[0];
    fc = locals.outv[1];
    fa = locals.outv[2];
    *(f32 *)&((ResrcHeader *)resource)->position.x = fb;
    *(f32 *)&((ResrcHeader *)resource)->position.y = fc;
    *(f32 *)&((ResrcHeader *)resource)->position.z = fa;

    matrix = (SceneCameraMatrix *)func_003e0f80();
    {
        u64 xy = *(u64 *)D_0063B190_abs;
        f32 z = ((SceneVecBits *)D_0063B190_abs)->z;
        locals.axis.raw = xy;
        locals.overlap.axisZ = z;
    }
    if ((*(u32 *)&((ResrcHeader *)resource)->flags & 0x08000000) != 0) {
        cameraResource = (ResrcHeader *)resource;
        *(u32 *)&cameraResource->flags &= ~0x08000000;
        fb = *(f32 *)&cameraResource->position.x;
        fc = *(f32 *)&cameraResource->position.y;
        fa = *(f32 *)&cameraResource->position.z;
        matrix->pos.x = fb;
        matrix->pos.y = fc;
        matrix->pos.z = fa;
        matrix->at.x = *(f32 *)&((ResrcHeader *)resource)->rotation.x - matrix->pos.x;
        matrix->at.y = *(f32 *)&((ResrcHeader *)resource)->rotation.y - matrix->pos.y;
        matrix->at.z = *(f32 *)&((ResrcHeader *)resource)->rotation.z - matrix->pos.z;
        RwV3dNormalize(&matrix->at, &matrix->at);

        axisY = locals.axis.value.y;
        axisZ = locals.overlap.axisZ;
        matrix->right.x =
            matrix->at.y * axisZ - matrix->at.z * axisY;
        fc = matrix->at.x;
        fa = matrix->at.z;
        axisX = locals.axis.value.x;
        matrix->right.y = fa * axisX - fc * axisZ;
        matrix->right.z =
            matrix->at.x * axisY - matrix->at.y * axisX;
        RwV3dNormalize(&matrix->right, &matrix->right);

        matrix->up.x =
            matrix->at.y * matrix->right.z -
            matrix->at.z * matrix->right.y;
        matrix->up.y =
            matrix->at.z * matrix->right.x -
            matrix->at.x * matrix->right.z;
        matrix->up.z =
            matrix->at.x * matrix->right.y -
            matrix->at.y * matrix->right.x;
        RwV3dNormalize(&matrix->up, &matrix->up);
        RwMatrixUpdate(matrix);
    } else {
        matrix->at.z = 1.0f;
        matrix->up.y = 1.0f;
        matrix->right.x = 1.0f;
        matrix->up.x = 0.0f;
        matrix->right.z = 0.0f;
        matrix->right.y = 0.0f;
        matrix->at.y = 0.0f;
        matrix->at.x = 0.0f;
        matrix->up.z = 0.0f;
        matrix->pos.z = 0.0f;
        matrix->pos.y = 0.0f;
        matrix->pos.x = 0.0f;
        matrix->flags |= 0x20003;

        RwMatrixRotate(matrix, locals.vec0, *(f32 *)&((ResrcHeader *)resource)->rotation.y, 1);
        RwMatrixRotate(matrix, locals.vec1, *(f32 *)&((ResrcHeader *)resource)->rotation.x, 1);
        RwMatrixRotate(matrix, locals.vec2, *(f32 *)&((ResrcHeader *)resource)->rotation.z, 1);
        RwMatrixTranslate(matrix, locals.outv, 2);
    }

    result = MT_Scene_GetShakeOffset(&locals.scratch[4]);
    if (result == 1) {
        locals.scratch[0] = locals.scratch[4];
        locals.scratch[1] = locals.scratch[5];
        locals.scratch[2] = 0.0f;
        RwMatrixTranslate(matrix, locals.scratch, 1);
    }

    func_003e9df0((void *)model);
    func_003e9cb0((void *)model, matrix, 0);
    func_003e0f40(matrix);
    /* Port: the event camera's field of view for the wide picture (src/render/p4gl_camera.c, video.cutscene_fov).
     * PCSX2's widescreen patch ("zoom fix", 0x0026c620..0x0026c658) divides this FOV by 1.2578125 here and nowhere else. */
    K_View_SetFov(scene, p4gl_scene_fov(*(f32 *)&((SceneCameraUpdate *)resource)->fov));
}
