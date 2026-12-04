/* a32kms: 让原版 SDL2 的 KMSDRM 后端挑中指定的 DSI 屏（无头文件版本）。 */
typedef unsigned int u32;
typedef unsigned long long u64;

typedef struct { int count_fbs; u32 *fbs; int count_crtcs; u32 *crtcs;
    int count_connectors; u32 *connectors; int count_encoders; u32 *encoders;
    u32 min_width, max_width, min_height, max_height; } drmModeRes;

typedef struct { u32 connector_id, encoder_id, connector_type, connector_type_id;
    u32 connection, mmWidth, mmHeight, subpixel;
    int count_modes; void *modes; int count_props; u32 *props; u64 *prop_values;
    int count_encoders; u32 *encoders; } drmModeConnector;

extern void *dlsym(void *handle, const char *symbol);
extern char *getenv(const char *name);
extern int atoi(const char *nptr);
extern void free(void *ptr);
#define RTLD_NEXT ((void *) -1L)
#define DSI_TYPE 16

static drmModeRes *(*real_get_res)(int);
static drmModeConnector *(*real_get_conn)(int, u32);

drmModeRes *drmModeGetResources(int fd)
{
    drmModeRes *r;
    const char *env;
    int want, idx, i;
    if (!real_get_res) real_get_res = dlsym(RTLD_NEXT, "drmModeGetResources");
    if (!real_get_conn) real_get_conn = dlsym(RTLD_NEXT, "drmModeGetConnector");
    if (!real_get_res || !real_get_conn) return 0;
    r = real_get_res(fd);
    if (!r || r->count_connectors < 2) return r;
    env = getenv("A32_KMS_DSI");
    want = env ? atoi(env) : 2;
    if (want <= 0) return r;
    idx = -1;
    for (i = 0; i < r->count_connectors; i++) {
        drmModeConnector *c = real_get_conn(fd, r->connectors[i]);
        int hit;
        if (!c) continue;
        hit = (c->connector_type == DSI_TYPE && (int)c->connector_type_id == want);
        free(c);
        if (hit) { idx = i; break; }
    }
    if (idx > 0) {
        u32 t = r->connectors[0];
        r->connectors[0] = r->connectors[idx];
        r->connectors[idx] = t;
    }
    return r;
}
