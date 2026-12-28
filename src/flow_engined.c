#define _GNU_SOURCE
#include <arpa/inet.h>
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <math.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/syscall.h>
#include <sys/system_properties.h>
#include <sys/timerfd.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <sys/xattr.h>
#include <time.h>
#include <unistd.h>

#ifndef CLOCK_BOOTTIME_ALARM
#define CLOCK_BOOTTIME_ALARM 9
#endif

#define FLOW_ENGINE_VERSION "v2.5.9"
#define APP_LABELS_PATH "/data/adb/flow_engine/run/app_labels.json"
#define APP_ICONS_DIR "/data/adb/flow_engine/run/icons"
#define THUMBS_DIR "/data/adb/flow_engine/run/thumbs"
#define CLEAN_LAST_PATH "/data/adb/flow_engine/run/clean_last.txt"
#define FW_RULES_PATH "/data/adb/flow_engine/firewall.rules"
#define ADB_DIR "/data/adb/flow_engine/adblock"
#define ADB_HOSTS_PATH "/data/adb/flow_engine/adblock/hosts"
#define ADB_SUSFS_MARK_PATH "/dev/.flow_engine_rt/adblock_susfs.active"
#define ADB_LIVE_HOSTS_PATH "/data/misc/net/hosts_cache"
#define ADB_SYS_HOSTS_PATH "/system/etc/hosts"
#define MAX_IPC_WORKERS 32

#define COMPANION_PKG "com.flow.app"
#define COMPANION_DATA_DIR "/data/user/0/" COMPANION_PKG
#define COMPANION_FILES_DIR COMPANION_DATA_DIR "/files"
#define COMPANION_IPC_PATH COMPANION_FILES_DIR "/.flow_ipc.json"
#define IPC_META_PATH "/dev/.flow_engine_rt/ipc_meta.env"

#define DATA_ROOT "/data/adb/flow_engine"
#define CONF_PATH "/data/adb/flow_engine/config.conf"
#define GAMELIST_PATH "/data/adb/flow_engine/gamelist.txt"
#define HIBLIST_PATH "/data/adb/flow_engine/hibernatelist.txt"
#define HIB_LAST_PATH "/data/adb/flow_engine/run/hib_last.txt"
#define DATA_DIR "/data/adb/flow_engine/data"
#define RUN_DIR "/data/adb/flow_engine/run"
#define RT_DIR "/dev/.flow_engine_rt"
#define PID_PATH "/data/adb/flow_engine/run/flow_engined.pid"
#define ROOT_MGR_CACHE_PATH "/data/adb/flow_engine/run/root_mgr.cache"
#define SLEEP_SNAP_PATH "/data/adb/flow_engine/run/sleep_snap.conf"
#define SAVER_SNAP_PATH "/data/adb/flow_engine/run/saver_snap.conf"
#define WEBUI_OPEN_PATH "/dev/.flow_engine_rt/webui_open"
#define PENDING_OV_PATH "/data/adb/flow_engine/run/pending_overlay"
#define BYPASS_LOCK_PATH "/data/adb/flow_engine/run/bypass_test.lock"
#define FULL_ONCE_PATH "/data/adb/flow_engine/run/charge_full_once"
#define THERMAL_PAUSED_PATH "/dev/.flow_engine_rt/thermal_paused"
#define GAME_NET_SNAP_PATH "/dev/.flow_engine_rt/game_net_snap.conf"
#define F2FS_GC_LAST_PATH "/data/adb/flow_engine/run/f2fs_gc_last.txt"
#define CTL_BIN_PATH "/data/adb/modules/flow_engine/bin/flow_ctl.sh"
#define LIVE_JSON_PATH "/dev/.flow_engine_rt/live.json"
#define LIVE_JSON_TMP "/dev/.flow_engine_rt/live.json.tmp"
#define STATE_JSON_PATH "/dev/.flow_engine_rt/state.json"
#define STATE_JSON_TMP "/dev/.flow_engine_rt/state.json.tmp"
#define TELEMETRY_JSON_PATH "/dev/.flow_engine_rt/telemetry.json"
#define TELEMETRY_JSON_TMP "/dev/.flow_engine_rt/telemetry.json.tmp"
#define LEGACY_LIVE_JSON_PATH "/data/adb/flow_engine/data/live.json"
#define LEGACY_STATE_JSON_PATH "/data/adb/flow_engine/data/state.json"
#define LEGACY_TELEMETRY_JSON_PATH "/data/adb/flow_engine/data/telemetry.json"
#define LEGACY_WEBUI_OPEN_PATH "/data/adb/flow_engine/run/webui_open"
#define TELEMETRY_CSV_PATH "/data/adb/flow_engine/data/telemetry_hist.csv"
#define CYCLE_STATE_PATH "/data/adb/flow_engine/data/cycle_state.txt"
#define CYCLE_HIST_PATH "/data/adb/flow_engine/data/cycle_history.csv"
#define CHARGE_STATE_PATH "/data/adb/flow_engine/data/charge_session_state.txt"
#define CHARGE_HIST_PATH "/data/adb/flow_engine/data/charge_history.csv"
#define MAX_HIST_ENTRIES 15
#define HEALTH_CSV_PATH "/data/adb/flow_engine/data/health_sessions.csv"
#define HEALTH_STATE_PATH "/data/adb/flow_engine/data/health_state.txt"
#define HEALTH_MIN_DSOC 35
#define MOD_PROP_PATH "/data/adb/modules/flow_engine/module.prop"
#define KCAL_DIR "/sys/devices/platform/kcal_ctrl.0"

#define BATT_UEVENT "/sys/class/power_supply/battery/uevent"
#define USB_TYPE "/sys/class/power_supply/usb/real_type"
#define USB_TYPE_ALT "/sys/class/power_supply/usb/type"
#define STOCK_CHG_CUR_PATH "/dev/.flow_engine_stock_chg_ua"
#define STOCK_CHG_MIN_UA 500000L
#define STOCK_CHG_MAX_UA 20000000L
#define HW_CAPS_ENV_PATH "/dev/.flow_engine_hw_caps.env"
#define STOCK_TUNING_PATH "/dev/.flow_engine_stock_tuning.conf"

#define GPU_FBUS "/sys/class/kgsl/kgsl-3d0/force_bus_on"
#define GPU_FCLK "/sys/class/kgsl/kgsl-3d0/force_clk_on"
#define GPU_BUS_SPLIT "/sys/class/kgsl/kgsl-3d0/bus_split"
#define GPU_THROT "/sys/class/kgsl/kgsl-3d0/throttling"

#define SCHED_UPMIG "/proc/sys/kernel/sched_upmigrate"
#define SCHED_DNMIG "/proc/sys/kernel/sched_downmigrate"
#define SCHED_LIB_NAME "/proc/sys/kernel/sched_lib_name"
#define SCHED_LIB_MASK "/proc/sys/kernel/sched_lib_mask_force"
#define DDR_LAT0_MIN "/sys/class/devfreq/soc:qcom,cpu0-llcc-ddr-lat/min_freq"
#define DDR_LAT6_MIN "/sys/class/devfreq/soc:qcom,cpu6-llcc-ddr-lat/min_freq"
#define L3_LAT0_MIN "/sys/class/devfreq/soc:qcom,cpu0-cpu-l3-lat/min_freq"
#define L3_LAT6_MIN "/sys/class/devfreq/soc:qcom,cpu6-cpu-l3-lat/min_freq"
#define GAME_SCHED_LIBS "libunity.so,libil2cpp.so,libUE4.so,libUE5.so,libmain.so,libgodot_android.so"

#define MAX_CLUSTERS 4
#define MAX_OPPS 64
#define MAX_GAMES 256
#define MAX_PKG_LEN 128

static volatile sig_atomic_t g_stop = 0;
static volatile sig_atomic_t g_ipc_resync_req = 0;
static volatile sig_atomic_t g_force_cfg_reload = 0;
static int g_wake_pipe[2] = {-1, -1};
static int g_ipc_stop_pipe[2] = {-1, -1};

typedef struct HwCapsTag HwCapsFwd;
typedef struct {
    int bypass_charging;
    int bypass_supported;
    int usb_online;
    char charge_state[32];
    int saver_active;
    int battery_saver_enabled;
    int battery_saver_auto_enabled;
    char battery_saver_level[16];
    int auto_sleep_active;
    char scroll_mode[32];
    int hibernator_enabled;
    int hib_listed;
    int game_booster_enabled;
    int game_active;
    char game_pkg[MAX_PKG_LEN];
    char game_mode_level[32];
    int capacity;
    long signed_ma;
    double temp_c;
} QsSnapshot;

static pthread_mutex_t g_ipc_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_ctl_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_heavy_ctl_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_clean_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_f2fs_gc_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_cache_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_screen_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_meta_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_dirsz_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_trash_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t g_hib_mu = PTHREAD_MUTEX_INITIALIZER;
static volatile int g_cfg_recycle_bin = 1;
static int g_clean_busy = 0;
static int g_f2fs_gc_busy = 0;
static int g_media_inflight = 0;
static unsigned long g_cfg_reload_req_seq = 0;
static unsigned long g_cfg_reload_done_seq = 0;
static unsigned long g_trash_seq = 0;
static volatile time_t g_last_api_ts = 0;
static int g_ipc_workers = 0;
static pthread_t g_meta_warmup_thread;
static int g_meta_warmup_started = 0;
static int g_ipc_port = 0;
static char g_ipc_token[65] = {0};
static int g_test_ipc_mode = 0;
static char *g_live_ram_json = NULL;
static size_t g_live_ram_len = 0;
static char *g_state_ram_json = NULL;
static size_t g_state_ram_len = 0;
static QsSnapshot g_qs_snap;

static void ipc_update_live_mem(const char *data, size_t len);
static void ipc_update_state_mem(const char *data, size_t len);
static void ipc_invalidate_caches(const char *scope);
static int is_valid_pkg_name(const char *s);
static void refresh_root_mgr_cache(int force);
static void read_root_mgr_pkg(char *out, size_t sz);
static void read_root_mgr_label(char *out, size_t sz);

static void set_thread_bg_prio(void) {
    (void)setpriority(PRIO_PROCESS, 0, 10);
#ifdef SYS_ioprio_set
    (void)syscall(SYS_ioprio_set, 1, 0, (3 << 13));
#endif
}

static unsigned long wake_main_loop(int reload_cfg) {
    unsigned long req_seq = 0;
    if (reload_cfg) {
        pthread_mutex_lock(&g_ipc_mu);
        g_cfg_reload_req_seq++;
        req_seq = g_cfg_reload_req_seq;
        pthread_mutex_unlock(&g_ipc_mu);
        g_force_cfg_reload = 1;
    }
    int fd = g_wake_pipe[1];
    if (fd >= 0) {
        char b = 1;
        ssize_t unused = write(fd, &b, 1);
        (void)unused;
    }
    return req_seq;
}

static void handle_sig(int sig) {
    (void)sig;
    g_stop = 1;
    int fd = g_wake_pipe[1];
    if (fd >= 0) {
        char b = 2;
        ssize_t unused = write(fd, &b, 1);
        (void)unused;
    }
    int ifd = g_ipc_stop_pipe[1];
    if (ifd >= 0) {
        char b = 2;
        ssize_t unused = write(ifd, &b, 1);
        (void)unused;
    }
}

static void handle_sighup(int sig) {
    (void)sig;
    g_ipc_resync_req = 1;
    int fd = g_wake_pipe[1];
    if (fd >= 0) {
        char b = 3;
        ssize_t unused = write(fd, &b, 1);
        (void)unused;
    }
}

static int ensure_dir(const char *path, mode_t mode) {
    struct stat st;
    if (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) return 0;
    return mkdir(path, mode);
}

static int read_file_str(const char *path, char *buf, size_t sz) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    ssize_t n = read(fd, buf, sz - 1);
    close(fd);
    if (n < 0) return -1;
    buf[n] = '\0';
    while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == ' ')) {
        buf[--n] = '\0';
    }
    return 0;
}

static long read_file_long(const char *path, long defval) {
    char buf[64];
    if (read_file_str(path, buf, sizeof(buf)) != 0 || buf[0] == '\0') return defval;
    char *end = NULL;
    long v = strtol(buf, &end, 10);
    if (end == buf) return defval;
    return v;
}

static int write_file_str(const char *path, const char *val) {
    int fd = open(path, O_WRONLY | O_TRUNC);
    if (fd < 0) return -1;
    size_t len = strlen(val);
    ssize_t n = write(fd, val, len);
    close(fd);
    return (n == (ssize_t)len) ? 0 : -1;
}

static int write_file_long(const char *path, long val) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%ld", val);
    return write_file_str(path, buf);
}

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} DynBuf;

static void db_init(DynBuf *b, size_t init_cap) {
    b->data = malloc(init_cap > 64 ? init_cap : 64);
    b->len = 0;
    b->cap = b->data ? (init_cap > 64 ? init_cap : 64) : 0;
    if (b->data) b->data[0] = '\0';
}

static void db_free(DynBuf *b) {
    free(b->data);
    b->data = NULL;
    b->len = 0;
    b->cap = 0;
}

static int db_ensure(DynBuf *b, size_t extra) {
    if (!b->data) return -1;
    if (b->len + extra + 1 <= b->cap) return 0;
    size_t ncap = b->cap * 2;
    if (ncap < b->len + extra + 1) ncap = b->len + extra + 1024;
    char *np = realloc(b->data, ncap);
    if (!np) return -1;
    b->data = np;
    b->cap = ncap;
    return 0;
}

static void db_append_n(DynBuf *b, const char *s, size_t n) {
    if (!s || n == 0) return;
    if (db_ensure(b, n) != 0) return;
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void db_append(DynBuf *b, const char *s) {
    if (s) db_append_n(b, s, strlen(s));
}

static void db_printf(DynBuf *b, const char *fmt, ...) {
    char stack_buf[1024];
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int n = vsnprintf(stack_buf, sizeof(stack_buf), fmt, ap);
    va_end(ap);
    if (n >= 0 && (size_t)n < sizeof(stack_buf)) {
        db_append_n(b, stack_buf, (size_t)n);
        va_end(ap2);
        return;
    }
    if (n > 0 && db_ensure(b, (size_t)n) == 0) {
        vsnprintf(b->data + b->len, (size_t)n + 1, fmt, ap2);
        b->len += (size_t)n;
    }
    va_end(ap2);
}

static void db_append_json_str(DynBuf *b, const char *s) {
    db_append_n(b, "\"", 1);
    if (s) {
        for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
            unsigned char c = *p;
            if (c == '"' || c == '\\') {
                char esc[2] = {'\\', (char)c};
                db_append_n(b, esc, 2);
            } else if (c == '\n') {
                db_append_n(b, "\\n", 2);
            } else if (c == '\r') {
                db_append_n(b, "\\r", 2);
            } else if (c == '\t') {
                db_append_n(b, "\\t", 2);
            } else if (c < 0x20) {
                db_printf(b, "\\u%04x", (unsigned int)c);
            } else {
                db_append_n(b, (const char *)p, 1);
            }
        }
    }
    db_append_n(b, "\"", 1);
}

static double timespec_diff_sec(const struct timespec *a, const struct timespec *b) {
    return (double)(a->tv_sec - b->tv_sec) + (double)(a->tv_nsec - b->tv_nsec) / 1e9;
}

static int64_t get_boottime_sec(void) {
    struct timespec ts;
    if (clock_gettime(CLOCK_BOOTTIME, &ts) == 0) {
        return (int64_t)ts.tv_sec;
    }
    return (int64_t)time(NULL);
}

static void arm_alarm_timerfd(int tfd, int64_t target_boot_sec, int64_t *last_target) {
    if (tfd < 0) return;
    if (target_boot_sec <= 0) {
        if (*last_target != 0) {
            struct itimerspec its;
            memset(&its, 0, sizeof(its));
            timerfd_settime(tfd, 0, &its, NULL);
            *last_target = 0;
        }
        return;
    }
    int64_t min_target = get_boottime_sec() + 1;
    if (target_boot_sec < min_target) target_boot_sec = min_target;
    if (*last_target == target_boot_sec) return;
    struct itimerspec its;
    memset(&its, 0, sizeof(its));
    its.it_value.tv_sec = (time_t)target_boot_sec;
    if (timerfd_settime(tfd, TFD_TIMER_ABSTIME, &its, NULL) == 0) {
        *last_target = target_boot_sec;
    }
}

/* Fork + execv with isolated process group and bounded timeout; kills whole process group on expiry. */
static int run_exec_capture_timeout(const char *path, char *const argv[], DynBuf *out_buf, int timeout_sec) {
    int pfd[2] = {-1, -1};
    if (out_buf && pipe2(pfd, O_CLOEXEC) != 0) return -1;

    pid_t pid = fork();
    if (pid < 0) {
        if (pfd[0] >= 0) close(pfd[0]);
        if (pfd[1] >= 0) close(pfd[1]);
        return -1;
    }
    if (pid == 0) {
        setpgid(0, 0);
        int nfd = open("/dev/null", O_RDWR);
        if (nfd >= 0) {
            dup2(nfd, STDIN_FILENO);
            if (!out_buf) dup2(nfd, STDOUT_FILENO);
            dup2(nfd, STDERR_FILENO);
            if (nfd > STDERR_FILENO) close(nfd);
        }
        if (out_buf) {
            dup2(pfd[1], STDOUT_FILENO);
            close(pfd[0]);
            if (pfd[1] != STDOUT_FILENO) close(pfd[1]);
        }
        execv(path, argv);
        _exit(127);
    }

    /* Best-effort race guard so child's pgid equals pid before any timeout kill(-pid). */
    setpgid(pid, pid);

    if (timeout_sec <= 0) timeout_sec = 45;
    struct timespec start_ts;
    clock_gettime(CLOCK_MONOTONIC, &start_ts);
    int timed_out = 0;

    if (out_buf) {
        close(pfd[1]);
        int fl = fcntl(pfd[0], F_GETFL, 0);
        if (fl >= 0) fcntl(pfd[0], F_SETFL, fl | O_NONBLOCK);
        char buf[4096];
        int eof = 0;
        while (!eof) {
            struct timespec now_ts;
            clock_gettime(CLOCK_MONOTONIC, &now_ts);
            double elapsed = timespec_diff_sec(&now_ts, &start_ts);
            int rem_ms = (int)((timeout_sec - elapsed) * 1000.0);
            if (rem_ms <= 0) {
                timed_out = 1;
                break;
            }
            struct pollfd pfd_in;
            pfd_in.fd = pfd[0];
            pfd_in.events = POLLIN;
            pfd_in.revents = 0;
            int prc = poll(&pfd_in, 1, rem_ms);
            if (prc < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (prc == 0) {
                timed_out = 1;
                break;
            }
            while (1) {
                ssize_t r = read(pfd[0], buf, sizeof(buf));
                if (r > 0) {
                    if (out_buf->len + (size_t)r <= (8 * 1024 * 1024)) {
                        db_append_n(out_buf, buf, (size_t)r);
                    }
                } else if (r == 0) {
                    eof = 1;
                    break;
                } else {
                    if (errno == EINTR) continue;
                    if (errno == EAGAIN || errno == EWOULDBLOCK) break;
                    eof = 1;
                    break;
                }
            }
        }
        close(pfd[0]);
    }

    int status = 0;
    if (!timed_out) {
        while (1) {
            pid_t w = waitpid(pid, &status, WNOHANG);
            if (w == pid) break;
            if (w < 0) {
                if (errno == EINTR) continue;
                return -1;
            }
            struct timespec now_ts;
            clock_gettime(CLOCK_MONOTONIC, &now_ts);
            if (timespec_diff_sec(&now_ts, &start_ts) >= (double)timeout_sec) {
                timed_out = 1;
                break;
            }
            struct timespec req = {0, 20000000L};
            nanosleep(&req, NULL);
        }
    }
    if (timed_out) {
        kill(-pid, SIGKILL);
        kill(pid, SIGKILL);
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
        }
        return -2;
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static int run_exec_capture(const char *path, char *const argv[], DynBuf *out_buf) {
    return run_exec_capture_timeout(path, argv, out_buf, 45);
}

static void get_prop_str(const char *name, char *out, size_t sz, const char *defval) {
    char tmp[PROP_VALUE_MAX] = {0};
    int len = __system_property_get(name, tmp);
    if (len > 0) snprintf(out, sz, "%s", tmp);
    else snprintf(out, sz, "%s", defval);
}

static void extract_bracketed(const char *in, char *out, size_t sz) {
    const char *l = strchr(in, '[');
    const char *r = l ? strchr(l + 1, ']') : NULL;
    if (l && r && (size_t)(r - l - 1) < sz) {
        size_t len = (size_t)(r - l - 1);
        memcpy(out, l + 1, len);
        out[len] = '\0';
    } else {
        out[0] = '\0';
    }
}

static void strip_brackets(const char *in, char *out, size_t sz) {
    size_t j = 0;
    int prev_sp = 1;
    for (size_t i = 0; in[i] && j + 1 < sz; i++) {
        char ch = in[i];
        if (ch == '[' || ch == ']') continue;
        if (ch == ' ' || ch == '\t') {
            if (!prev_sp) {
                out[j++] = ' ';
                prev_sp = 1;
            }
        } else {
            out[j++] = ch;
            prev_sp = 0;
        }
    }
    while (j > 0 && out[j - 1] == ' ') j--;
    out[j] = '\0';
}

typedef struct {
    int policy_id;
    char dir[96];
    char cpus_str[32];
    char avail_govs[128];
    char avail_freqs[256];
    long opps[MAX_OPPS];
    int opp_count;
    char stock_gov[32];
    long stock_min;
    long stock_max;
} ClusterInfo;

typedef struct {
    char device[64];
    char kernel_version[128];
    int is_miatoll;
    int is_flow_kernel;
    int sdk_int;
    long mem_total_mb;
    char home_launcher[128];
    char ime_pkg[128];

    int cluster_count;
    ClusterInfo clusters[MAX_CLUSTERS];
    int little_idx;
    int big_idx;
    char little_label[48];
    char big_label[48];
    char bg_cpuset_game[24];
    unsigned int big_cpu_mask;
    int cpu_core_count;
    char cpu_topo[48];

    int gpu_available;
    char gpu_backend[16];
    char gpu_label[48];
    char gpu_gov_path[160];
    char gpu_min_path[160];
    char gpu_max_path[160];
    char gpu_cur_path[160];
    char gpu_busy_path[160];
    char gpu_avail_govs[256];
    char gpu_avail_freqs[384];
    long gpu_opps[MAX_OPPS];
    int gpu_opp_count;
    long gpu_freq_div;
    long stock_gpu_min;
    long stock_gpu_max;
    char stock_gpu_gov[48];
    int has_kgsl_knobs;

    char io_sched_path[128];
    char io_wbt_path[128];
    char io_avail[128];
    char stock_io_sched[32];
    char tcp_avail[128];
    char stock_tcp_cc[32];

    char backlight_path[160];
    char drm_dpms_path[160];
    int cpu_zone;
    int skin_zone;

    char chg_sw_path[160];
    char chg_sw_en[8];
    char chg_sw_dis[8];
    char chg_sw_label[64];
    int bypass_supported;
    int chg_is_input_suspend;
    char chg_supply_dirs[8][128];
    int chg_supply_count;

    char cur_max_path[160];
    char cur_en_path[160];
    int cur_limit_mode; /* 0=none, 1=qcom_restrict, 2=sysfs_fcc */
    int cur_limit_supported;
    long stock_charge_max_ua;

    int current_invert; /* 1 = -raw (QCOM), 0 = +raw (std Linux), -1 = auto */
    long current_div;   /* 1000 for uA, 1 for mA */
    int div_low_streak;
    int inv_mismatch_streak;

    char uclamp_top_min[128];
    char uclamp_top_lat[128];
    char uclamp_bg_max[128];
    char uclamp_sysbg_max[128];
    char cpuset_bg_cpus[128];
    char top_app_procs[128];

    int has_sched_migrate;
    int has_sched_lib;
    int has_ddr_l3;

    char thermal_svc[48];
    int f2fs_available;
    char f2fs_sysfs_dir[128];

    int kcal_available;
    int rro_available;
    int game_mode_supported;
    int game_downscale_supported;
    int soft_hib_native;
} HwCaps;

typedef struct {
    int load_pct;
    int core_count;
    long core_mhz[16];
    unsigned long long prev_total;
    unsigned long long prev_idle;
    int has_prev;
} CpuLiveStats;

static void probe_f2fs(HwCaps *hc) {
    if (!hc) return;
    hc->f2fs_available = 0;
    hc->f2fs_sysfs_dir[0] = '\0';
    FILE *f = fopen("/proc/mounts", "r");
    if (!f) return;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        char dev[256], mnt[256], fstype[64];
        if (sscanf(line, "%255s %255s %63s", dev, mnt, fstype) != 3) continue;
        if (strcmp(mnt, "/data") != 0 || strcmp(fstype, "f2fs") != 0) continue;
        char resolved[PATH_MAX] = {0};
        if (realpath(dev, resolved) == NULL) {
            snprintf(resolved, sizeof(resolved), "%s", dev);
        }
        const char *slash = strrchr(resolved, '/');
        const char *base = slash ? (slash + 1) : resolved;
        if (!base[0]) continue;
        char sdir[128], gc_path[160];
        snprintf(sdir, sizeof(sdir), "/sys/fs/f2fs/%.100s", base);
        snprintf(gc_path, sizeof(gc_path), "%s/gc_urgent", sdir);
        if (access(gc_path, W_OK) == 0) {
            hc->f2fs_available = 1;
            snprintf(hc->f2fs_sysfs_dir, sizeof(hc->f2fs_sysfs_dir), "%s", sdir);
            break;
        }
    }
    fclose(f);
}

static void read_cpu_live_stats(CpuLiveStats *cpu, const HwCaps *hc) {
    if (!cpu) return;
    int cnt = (hc && hc->cpu_core_count > 0 && hc->cpu_core_count <= 16) ? hc->cpu_core_count : 8;
    cpu->core_count = cnt;

    FILE *sf = fopen("/proc/stat", "r");
    if (sf) {
        char line[256];
        if (fgets(line, sizeof(line), sf)) {
            unsigned long long u = 0, n = 0, s = 0, id = 0, io = 0, irq = 0, sirq = 0, st = 0;
            int nf = sscanf(line, "cpu %llu %llu %llu %llu %llu %llu %llu %llu",
                            &u, &n, &s, &id, &io, &irq, &sirq, &st);
            if (nf >= 4) {
                unsigned long long tot = u + n + s + id + io + irq + sirq + st;
                unsigned long long idl = id + io;
                if (cpu->has_prev && tot > cpu->prev_total) {
                    unsigned long long dt = tot - cpu->prev_total;
                    unsigned long long di = (idl >= cpu->prev_idle) ? (idl - cpu->prev_idle) : 0;
                    if (di > dt) di = dt;
                    int pct = (int)(((dt - di) * 100ULL + dt / 2ULL) / dt);
                    if (pct < 0) pct = 0;
                    if (pct > 100) pct = 100;
                    cpu->load_pct = pct;
                }
                cpu->prev_total = tot;
                cpu->prev_idle = idl;
                cpu->has_prev = 1;
            }
        }
        fclose(sf);
    }

    for (int i = 0; i < cnt; i++) {
        char onp[96], fp[96];
        snprintf(onp, sizeof(onp), "/sys/devices/system/cpu/cpu%d/online", i);
        if (read_file_long(onp, 1) == 0) {
            cpu->core_mhz[i] = 0;
            continue;
        }
        snprintf(fp, sizeof(fp), "/sys/devices/system/cpu/cpu%d/cpufreq/scaling_cur_freq", i);
        long khz = read_file_long(fp, 0);
        cpu->core_mhz[i] = (khz > 0) ? (khz / 1000) : 0;
    }
}

static int parse_opps(const char *str, long *opps, int max_opps) {
    if (!str || !str[0]) return 0;
    int cnt = 0;
    const char *p = str;
    while (*p && cnt < max_opps) {
        while (*p && !isdigit((unsigned char)*p)) p++;
        if (!*p) break;
        char *end = NULL;
        long v = strtol(p, &end, 10);
        p = end;
        if (v <= 0) continue;
        int dup = 0;
        for (int i = 0; i < cnt; i++) {
            if (opps[i] == v) { dup = 1; break; }
        }
        if (!dup) opps[cnt++] = v;
    }
    for (int i = 1; i < cnt; i++) {
        long key = opps[i];
        int j = i - 1;
        while (j >= 0 && opps[j] > key) {
            opps[j + 1] = opps[j];
            j--;
        }
        opps[j + 1] = key;
    }
    return cnt;
}

static long pick_opp_by_ratio(const long *opps, int cnt, double ratio, int round_down) {
    if (cnt <= 0) return 0;
    double target = (double)opps[cnt - 1] * ratio;
    if (round_down) {
        long chosen = opps[0];
        for (int i = 0; i < cnt; i++) {
            if ((double)opps[i] <= target + 1.0) chosen = opps[i];
        }
        return chosen;
    }
    long best = opps[0];
    double best_diff = 1e18;
    for (int i = 0; i < cnt; i++) {
        double d = (double)opps[i] - target;
        if (d < 0) d = -d;
        if (d < best_diff) {
            best_diff = d;
            best = opps[i];
        }
    }
    return best;
}

static unsigned int parse_cpu_list_mask(const char *cpus_str) {
    if (!cpus_str || !cpus_str[0]) return 0;
    unsigned int mask = 0;
    const char *p = cpus_str;
    while (*p) {
        while (*p == ' ' || *p == ',') p++;
        if (!isdigit((unsigned char)*p)) break;
        char *end = NULL;
        long a = strtol(p, &end, 10);
        long b = a;
        if (*end == '-') {
            p = end + 1;
            b = strtol(p, &end, 10);
        }
        p = end;
        if (a < 0) a = 0;
        if (b > 31) b = 31;
        for (long c = a; c <= b; c++) mask |= (1U << (unsigned int)c);
    }
    return mask;
}

static int is_sysfs_truly_writable(const char *path) {
    struct stat st;
    if (!path || !path[0]) return 0;
    if (stat(path, &st) != 0) return 0;
    if ((st.st_mode & 0222) == 0) return 0;
    return access(path, W_OK) == 0;
}

static long compute_stock_charge_hwm_ua(long current_ua, long saved_ua, long live_ua) {
    long best = 0;
    long vals[3] = { current_ua, saved_ua, live_ua };
    for (int i = 0; i < 3; i++) {
        long v = vals[i];
        if (v >= STOCK_CHG_MIN_UA && v <= STOCK_CHG_MAX_UA && v > best) {
            best = v;
        }
    }
    return best;
}

static long read_stock_charge_cur_ua(void) {
    long v = read_file_long(STOCK_CHG_CUR_PATH, 0);
    return (v >= STOCK_CHG_MIN_UA && v <= STOCK_CHG_MAX_UA) ? v : 0;
}

static long read_live_stock_charge_cur_ua(const HwCaps *hc) {
    if (!hc || !hc->cur_limit_supported) return 0;
    if (hc->cur_limit_mode == 1) {
        static const char *const stock_nodes[] = {
            "/sys/class/power_supply/battery/constant_charge_current_max",
            "/sys/class/power_supply/main/constant_charge_current_max",
        };
        long best = 0;
        for (size_t i = 0; i < sizeof(stock_nodes) / sizeof(stock_nodes[0]); i++) {
            long sv = read_file_long(stock_nodes[i], 0);
            best = compute_stock_charge_hwm_ua(best, 0, sv);
        }
        return best;
    }
    if (!hc->cur_max_path[0] || access(hc->cur_max_path, R_OK) != 0) return 0;
    return compute_stock_charge_hwm_ua(0, 0, read_file_long(hc->cur_max_path, 0));
}

static int snapshot_stock_charge_cur(HwCaps *hc) {
    if (!hc || !hc->cur_limit_supported) return 0;
    long file_ua = read_stock_charge_cur_ua();
    long live_ua = read_live_stock_charge_cur_ua(hc);
    long prev_hw = hc->stock_charge_max_ua;
    long best = compute_stock_charge_hwm_ua(prev_hw, file_ua, live_ua);
    if (best < STOCK_CHG_MIN_UA) return 0;

    int raised = (best > prev_hw);
    hc->stock_charge_max_ua = best;

    if (file_ua < best || access(STOCK_CHG_CUR_PATH, F_OK) != 0) {
        char tmp[128];
        snprintf(tmp, sizeof(tmp), "%s.tmp", STOCK_CHG_CUR_PATH);
        int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (fd >= 0) {
            dprintf(fd, "%ld\n", best);
            close(fd);
            chmod(tmp, 0644);
            rename(tmp, STOCK_CHG_CUR_PATH);
        }
    }
    return raised;
}

static void restore_stock_charge_cur(const HwCaps *hc) {
    if (!hc->cur_limit_supported) return;
    if (hc->cur_limit_mode == 1) {
        if (hc->cur_en_path[0]) write_file_long(hc->cur_en_path, 0);
        return;
    }
    if (!hc->cur_max_path[0]) return;
    long stock = read_stock_charge_cur_ua();
    if (stock < 500000) stock = hc->stock_charge_max_ua;
    if (stock >= 500000) {
        write_file_long(hc->cur_max_path, stock);
    }
}

static double read_cpu_temp(int zone) {
    if (zone < 0) return 0.0;
    char path[128];
    snprintf(path, sizeof(path), "/sys/class/thermal/thermal_zone%d/temp", zone);
    long t = read_file_long(path, 0);
    if (t <= -20000 || t == 0) return 0.0;
    if (labs(t) >= 10000) return t / 1000.0;
    if (labs(t) >= 200) return t / 10.0;
    return (double)t;
}

static int find_cpu_thermal_zone(void) {
    static const char *const prefs[] = {
        "cpu-0-0-usr", "cpu-1-0-usr", "cpuss-0", "cpuss-1",
        "cpu0-gold-usr", "cpu-1-4-usr", "mtktscpu", "soc_max",
        "BIG", "cpu_big", "tsens_tz_sensor"
    };
    char path[128], type[64];
    size_t nprefs = sizeof(prefs) / sizeof(prefs[0]);
    for (size_t p = 0; p < nprefs; p++) {
        for (int i = 0; i < 128; i++) {
            snprintf(path, sizeof(path), "/sys/class/thermal/thermal_zone%d/type", i);
            if (read_file_str(path, type, sizeof(type)) != 0) continue;
            if (strcmp(type, prefs[p]) == 0) {
                double tv = read_cpu_temp(i);
                if (tv >= 5.0 && tv <= 125.0) return i;
            }
        }
    }
    return -1;
}

static int find_skin_thermal_zone(void) {
    static const char *const prefs[] = {
        "quiet-therm-usr", "sdm-skin-therm-usr", "chg-skin-therm-usr",
        "xo-therm-usr", "xo-therm", "mtkts_bts", "ap_ntc",
        "skin_therm", "skin-therm", "VIRTUAL-SKIN", "back_therm"
    };
    char path[128], type[64];
    size_t nprefs = sizeof(prefs) / sizeof(prefs[0]);
    for (size_t p = 0; p < nprefs; p++) {
        for (int i = 0; i < 128; i++) {
            snprintf(path, sizeof(path), "/sys/class/thermal/thermal_zone%d/type", i);
            if (read_file_str(path, type, sizeof(type)) != 0) continue;
            if (strcmp(type, prefs[p]) == 0) {
                double tv = read_cpu_temp(i);
                if (tv >= 5.0 && tv <= 110.0) return i;
            }
        }
    }
    return -1;
}

static int is_miatoll_name(const char *dev) {
    if (!dev || !dev[0]) return 0;
    return (strcasecmp(dev, "miatoll") == 0 ||
            strncasecmp(dev, "curtana", 7) == 0 ||
            strncasecmp(dev, "joyeuse", 7) == 0 ||
            strncasecmp(dev, "excalibur", 9) == 0 ||
            strncasecmp(dev, "gram", 4) == 0);
}

static void pick_first_writable(const char *const *cands, size_t n, char *out, size_t sz) {
    for (size_t i = 0; i < n; i++) {
        if (access(cands[i], W_OK) == 0) {
            snprintf(out, sz, "%s", cands[i]);
            return;
        }
    }
    if (n > 0) snprintf(out, sz, "%s", cands[0]);
}

static void probe_io_block(HwCaps *hc) {
    static const char *const blk_cands[] = {
        "sda", "sdb", "sdc", "sdd", "sde", "sdf", "sdg", "sdh",
        "mmcblk0", "mmcblk1", "nvme0n1"
    };
    char fallback_sched[128] = "", fallback_wbt[128] = "", fallback_avail[128] = "", fallback_cur[32] = "";
    for (size_t i = 0; i < sizeof(blk_cands) / sizeof(blk_cands[0]); i++) {
        char sp[128], wp[128], raw[128] = {0}, avail[128] = {0}, cur[32] = {0};
        snprintf(sp, sizeof(sp), "/sys/block/%s/queue/scheduler", blk_cands[i]);
        if (read_file_str(sp, raw, sizeof(raw)) != 0 || raw[0] == '\0') continue;
        snprintf(wp, sizeof(wp), "/sys/block/%s/queue/wbt_lat_usec", blk_cands[i]);
        strip_brackets(raw, avail, sizeof(avail));
        const char *l = strchr(raw, '[');
        const char *r = l ? strchr(l + 1, ']') : NULL;
        if (l && r && (size_t)(r - l - 1) < sizeof(cur)) {
            memcpy(cur, l + 1, (size_t)(r - l - 1));
            cur[r - l - 1] = '\0';
        }
        if (!fallback_sched[0]) {
            snprintf(fallback_sched, sizeof(fallback_sched), "%s", sp);
            if (access(wp, R_OK) == 0) snprintf(fallback_wbt, sizeof(fallback_wbt), "%s", wp);
            snprintf(fallback_avail, sizeof(fallback_avail), "%s", avail);
            snprintf(fallback_cur, sizeof(fallback_cur), "%s", cur);
        }
        if (strcmp(avail, "none") != 0) {
            snprintf(hc->io_sched_path, sizeof(hc->io_sched_path), "%s", sp);
            if (access(wp, R_OK) == 0) snprintf(hc->io_wbt_path, sizeof(hc->io_wbt_path), "%s", wp);
            snprintf(hc->io_avail, sizeof(hc->io_avail), "%s", avail);
            snprintf(hc->stock_io_sched, sizeof(hc->stock_io_sched), "%s", cur);
            return;
        }
    }
    if (fallback_sched[0]) {
        snprintf(hc->io_sched_path, sizeof(hc->io_sched_path), "%s", fallback_sched);
        snprintf(hc->io_wbt_path, sizeof(hc->io_wbt_path), "%s", fallback_wbt);
        snprintf(hc->io_avail, sizeof(hc->io_avail), "%s", fallback_avail);
        snprintf(hc->stock_io_sched, sizeof(hc->stock_io_sched), "%s", fallback_cur);
    }
}

static void probe_screen_nodes(HwCaps *hc) {
    static const char *const bl_prefs[] = {"panel0-backlight", "lcd-backlight", "backlight"};
    for (size_t i = 0; i < sizeof(bl_prefs) / sizeof(bl_prefs[0]); i++) {
        char bp[160], mp[160];
        snprintf(bp, sizeof(bp), "/sys/class/backlight/%s/brightness", bl_prefs[i]);
        snprintf(mp, sizeof(mp), "/sys/class/backlight/%s/max_brightness", bl_prefs[i]);
        if (access(bp, R_OK) == 0 && read_file_long(mp, 1) > 0) {
            snprintf(hc->backlight_path, sizeof(hc->backlight_path), "%s", bp);
            break;
        }
    }
    if (!hc->backlight_path[0]) {
        DIR *d = opendir("/sys/class/backlight");
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) != NULL) {
                if (de->d_name[0] == '.' || strcasestr(de->d_name, "kbd")) continue;
                char bp[320];
                snprintf(bp, sizeof(bp), "/sys/class/backlight/%.128s/brightness", de->d_name);
                if (access(bp, R_OK) == 0) {
                    snprintf(hc->backlight_path, sizeof(hc->backlight_path), "%s", bp);
                    break;
                }
            }
            closedir(d);
        }
    }

    DIR *drm = opendir("/sys/class/drm");
    if (drm) {
        struct dirent *de;
        char fallback[160] = "";
        while ((de = readdir(drm)) != NULL) {
            if (de->d_name[0] == '.' || strcasestr(de->d_name, "Virtual")) continue;
            char dp[320];
            snprintf(dp, sizeof(dp), "/sys/class/drm/%.128s/dpms", de->d_name);
            if (access(dp, R_OK) != 0) continue;
            if (strcasestr(de->d_name, "DSI") || strcasestr(de->d_name, "eDP")) {
                snprintf(hc->drm_dpms_path, sizeof(hc->drm_dpms_path), "%s", dp);
                break;
            }
            if (!fallback[0]) snprintf(fallback, sizeof(fallback), "%s", dp);
        }
        closedir(drm);
        if (!hc->drm_dpms_path[0] && fallback[0]) {
            snprintf(hc->drm_dpms_path, sizeof(hc->drm_dpms_path), "%s", fallback);
        }
    }
}

static void probe_gpu(HwCaps *hc) {
    if (access("/sys/class/kgsl/kgsl-3d0/devfreq/cur_freq", R_OK) == 0 ||
        access("/sys/class/kgsl/kgsl-3d0/devfreq/available_frequencies", R_OK) == 0) {
        snprintf(hc->gpu_backend, sizeof(hc->gpu_backend), "kgsl");
        snprintf(hc->gpu_label, sizeof(hc->gpu_label), "Adreno GPU");
        snprintf(hc->gpu_gov_path, sizeof(hc->gpu_gov_path), "/sys/class/kgsl/kgsl-3d0/devfreq/governor");
        snprintf(hc->gpu_min_path, sizeof(hc->gpu_min_path), "/sys/class/kgsl/kgsl-3d0/devfreq/min_freq");
        snprintf(hc->gpu_max_path, sizeof(hc->gpu_max_path), "/sys/class/kgsl/kgsl-3d0/devfreq/max_freq");
        snprintf(hc->gpu_cur_path, sizeof(hc->gpu_cur_path), "/sys/class/kgsl/kgsl-3d0/devfreq/cur_freq");
        if (access("/sys/class/kgsl/kgsl-3d0/gpu_busy_percentage", R_OK) == 0) {
            snprintf(hc->gpu_busy_path, sizeof(hc->gpu_busy_path), "/sys/class/kgsl/kgsl-3d0/gpu_busy_percentage");
        }
        read_file_str("/sys/class/kgsl/kgsl-3d0/devfreq/available_governors", hc->gpu_avail_govs, sizeof(hc->gpu_avail_govs));
        read_file_str("/sys/class/kgsl/kgsl-3d0/devfreq/available_frequencies", hc->gpu_avail_freqs, sizeof(hc->gpu_avail_freqs));
        hc->gpu_freq_div = 1000000;
        hc->gpu_opp_count = parse_opps(hc->gpu_avail_freqs, hc->gpu_opps, MAX_OPPS);
        read_file_str(hc->gpu_gov_path, hc->stock_gpu_gov, sizeof(hc->stock_gpu_gov));
        hc->stock_gpu_min = read_file_long(hc->gpu_min_path, 0);
        hc->stock_gpu_max = read_file_long(hc->gpu_max_path, 0);
        hc->has_kgsl_knobs = (access(GPU_BUS_SPLIT, W_OK) == 0 || access(GPU_FBUS, W_OK) == 0);
        hc->gpu_available = 1;
        return;
    }

    if (access("/sys/kernel/gpu/gpu_clock", R_OK) == 0 ||
        access("/sys/kernel/gpu/gpu_available_clock", R_OK) == 0) {
        snprintf(hc->gpu_backend, sizeof(hc->gpu_backend), "sys_gpu");
        snprintf(hc->gpu_label, sizeof(hc->gpu_label), "GPU");
        snprintf(hc->gpu_gov_path, sizeof(hc->gpu_gov_path), "/sys/kernel/gpu/gpu_governor");
        snprintf(hc->gpu_min_path, sizeof(hc->gpu_min_path), "/sys/kernel/gpu/gpu_min_clock");
        snprintf(hc->gpu_max_path, sizeof(hc->gpu_max_path), "/sys/kernel/gpu/gpu_max_clock");
        snprintf(hc->gpu_cur_path, sizeof(hc->gpu_cur_path), "/sys/kernel/gpu/gpu_clock");
        if (access("/sys/kernel/gpu/gpu_busy", R_OK) == 0) {
            snprintf(hc->gpu_busy_path, sizeof(hc->gpu_busy_path), "/sys/kernel/gpu/gpu_busy");
        }
        read_file_str("/sys/kernel/gpu/gpu_available_governor", hc->gpu_avail_govs, sizeof(hc->gpu_avail_govs));
        if (read_file_str("/sys/kernel/gpu/gpu_available_clock", hc->gpu_avail_freqs, sizeof(hc->gpu_avail_freqs)) != 0) {
            read_file_str("/sys/kernel/gpu/gpu_freq_table", hc->gpu_avail_freqs, sizeof(hc->gpu_avail_freqs));
        }
        hc->gpu_opp_count = parse_opps(hc->gpu_avail_freqs, hc->gpu_opps, MAX_OPPS);
        long top = (hc->gpu_opp_count > 0) ? hc->gpu_opps[hc->gpu_opp_count - 1] : read_file_long(hc->gpu_max_path, 0);
        hc->gpu_freq_div = (top > 10000000) ? 1000000 : ((top > 10000) ? 1000 : 1);
        read_file_str(hc->gpu_gov_path, hc->stock_gpu_gov, sizeof(hc->stock_gpu_gov));
        hc->stock_gpu_min = read_file_long(hc->gpu_min_path, 0);
        hc->stock_gpu_max = read_file_long(hc->gpu_max_path, 0);
        hc->gpu_available = 1;
        return;
    }

    DIR *d = opendir("/sys/class/devfreq");
    if (d) {
        struct dirent *de;
        while ((de = readdir(d)) != NULL) {
            if (de->d_name[0] == '.') continue;
            if (strcasestr(de->d_name, "ddr") || strcasestr(de->d_name, "lat") ||
                strcasestr(de->d_name, "l3") || strcasestr(de->d_name, "bw") ||
                strcasestr(de->d_name, "ufs")) continue;
            if (!(strcasestr(de->d_name, "mali") || strcasestr(de->d_name, "sgpu") ||
                  strcasestr(de->d_name, "pvr") || strcasestr(de->d_name, "panfrost") ||
                  strcasestr(de->d_name, "gpu"))) continue;
            char base[256];
            snprintf(base, sizeof(base), "/sys/class/devfreq/%.128s", de->d_name);
            char af[300], cf[300];
            snprintf(af, sizeof(af), "%s/available_frequencies", base);
            snprintf(cf, sizeof(cf), "%s/cur_freq", base);
            if (access(af, R_OK) != 0 && access(cf, R_OK) != 0) continue;

            snprintf(hc->gpu_backend, sizeof(hc->gpu_backend), "devfreq");
            snprintf(hc->gpu_label, sizeof(hc->gpu_label), "%s",
                     strcasestr(de->d_name, "mali") ? "Mali GPU" :
                     (strcasestr(de->d_name, "sgpu") ? "Xclipse GPU" : "GPU"));
            snprintf(hc->gpu_gov_path, sizeof(hc->gpu_gov_path), "%s/governor", base);
            snprintf(hc->gpu_min_path, sizeof(hc->gpu_min_path), "%s/min_freq", base);
            snprintf(hc->gpu_max_path, sizeof(hc->gpu_max_path), "%s/max_freq", base);
            snprintf(hc->gpu_cur_path, sizeof(hc->gpu_cur_path), "%s/cur_freq", base);
            char ag[300], bp[300];
            snprintf(ag, sizeof(ag), "%s/available_governors", base);
            snprintf(bp, sizeof(bp), "%s/load", base);
            if (access(bp, R_OK) == 0) snprintf(hc->gpu_busy_path, sizeof(hc->gpu_busy_path), "%s", bp);
            read_file_str(ag, hc->gpu_avail_govs, sizeof(hc->gpu_avail_govs));
            read_file_str(af, hc->gpu_avail_freqs, sizeof(hc->gpu_avail_freqs));
            hc->gpu_opp_count = parse_opps(hc->gpu_avail_freqs, hc->gpu_opps, MAX_OPPS);
            long top = (hc->gpu_opp_count > 0) ? hc->gpu_opps[hc->gpu_opp_count - 1] : read_file_long(hc->gpu_max_path, 0);
            hc->gpu_freq_div = (top > 10000000) ? 1000000 : ((top > 10000) ? 1000 : 1);
            read_file_str(hc->gpu_gov_path, hc->stock_gpu_gov, sizeof(hc->stock_gpu_gov));
            hc->stock_gpu_min = read_file_long(hc->gpu_min_path, 0);
            hc->stock_gpu_max = read_file_long(hc->gpu_max_path, 0);
            hc->gpu_available = 1;
            break;
        }
        closedir(d);
    }

    if (!hc->gpu_available) {
        snprintf(hc->gpu_backend, sizeof(hc->gpu_backend), "none");
        snprintf(hc->gpu_label, sizeof(hc->gpu_label), "GPU");
        hc->gpu_freq_div = 1000000;
    }
}

static void probe_power_nodes(HwCaps *hc) {
    static const struct {
        const char *path;
        const char *en;
        const char *dis;
        const char *lbl;
    } chg_switches[] = {
        {"/sys/class/power_supply/battery/charging_enabled", "1", "0", "battery/charging_enabled"},
        {"/sys/class/power_supply/battery/charge_enabled", "1", "0", "battery/charge_enabled"},
        {"/sys/class/power_supply/battery/input_suspend", "0", "1", "battery/input_suspend"},
        {"/sys/class/power_supply/battery/charge_disable", "0", "1", "battery/charge_disable"},
        {"/sys/class/power_supply/battery/batt_slate_mode", "0", "1", "battery/batt_slate_mode"},
        {"/sys/class/power_supply/battery/store_mode", "0", "1", "battery/store_mode"},
        {"/sys/class/power_supply/mtk-master-charger/charging_enabled", "1", "0", "mtk-master-charger/charging_enabled"},
        {"/sys/class/power_supply/google,charger/charge_disable", "0", "1", "google,charger/charge_disable"},
        {"/sys/class/oplus_chg/battery/mmi_charging_enable", "1", "0", "oplus_chg/mmi_charging_enable"},
        {"/sys/class/qcom-battery/input_suspend", "0", "1", "qcom-battery/input_suspend"},
    };
    for (size_t i = 0; i < sizeof(chg_switches) / sizeof(chg_switches[0]); i++) {
        if (access(chg_switches[i].path, W_OK) == 0) {
            snprintf(hc->chg_sw_path, sizeof(hc->chg_sw_path), "%s", chg_switches[i].path);
            snprintf(hc->chg_sw_en, sizeof(hc->chg_sw_en), "%s", chg_switches[i].en);
            snprintf(hc->chg_sw_dis, sizeof(hc->chg_sw_dis), "%s", chg_switches[i].dis);
            snprintf(hc->chg_sw_label, sizeof(hc->chg_sw_label), "%s", chg_switches[i].lbl);
            hc->bypass_supported = 1;
            hc->chg_is_input_suspend = (strstr(hc->chg_sw_path, "input_suspend") != NULL);
            break;
        }
    }
    if (!hc->bypass_supported) {
        snprintf(hc->chg_sw_label, sizeof(hc->chg_sw_label), "none");
    }

    hc->chg_supply_count = 0;
    if (access("/sys/class/power_supply/usb/online", R_OK) == 0 ||
        access("/sys/class/power_supply/usb/present", R_OK) == 0) {
        snprintf(hc->chg_supply_dirs[hc->chg_supply_count++], 128, "/sys/class/power_supply/usb");
    }
    {
        DIR *d = opendir("/sys/class/power_supply");
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) != NULL && hc->chg_supply_count < 8) {
                if (de->d_name[0] == '.') continue;
                if (strcasecmp(de->d_name, "usb") == 0 ||
                    strcasecmp(de->d_name, "battery") == 0 ||
                    strcasecmp(de->d_name, "bms") == 0 ||
                    strcasecmp(de->d_name, "main") == 0) continue;
                char tp[256], op[256], tval[64] = {0};
                snprintf(tp, sizeof(tp), "/sys/class/power_supply/%.100s/type", de->d_name);
                snprintf(op, sizeof(op), "/sys/class/power_supply/%.100s/online", de->d_name);
                if (access(op, R_OK) != 0) continue;
                read_file_str(tp, tval, sizeof(tval));
                if (strcasecmp(tval, "Battery") == 0 || strcasecmp(tval, "BMS") == 0) continue;
                snprintf(hc->chg_supply_dirs[hc->chg_supply_count++], 128,
                         "/sys/class/power_supply/%.100s", de->d_name);
            }
            closedir(d);
        }
    }

    static const char *const stock_nodes[] = {
        "/sys/class/power_supply/battery/constant_charge_current_max",
        "/sys/class/power_supply/main/constant_charge_current_max",
    };
    hc->stock_charge_max_ua = read_stock_charge_cur_ua();
    for (size_t i = 0; i < sizeof(stock_nodes) / sizeof(stock_nodes[0]); i++) {
        long sv = read_file_long(stock_nodes[i], 0);
        hc->stock_charge_max_ua = compute_stock_charge_hwm_ua(hc->stock_charge_max_ua, 0, sv);
    }

    if (is_sysfs_truly_writable("/sys/class/qcom-battery/restrict_chg") &&
        is_sysfs_truly_writable("/sys/class/qcom-battery/restrict_cur")) {
        snprintf(hc->cur_en_path, sizeof(hc->cur_en_path), "/sys/class/qcom-battery/restrict_chg");
        snprintf(hc->cur_max_path, sizeof(hc->cur_max_path), "/sys/class/qcom-battery/restrict_cur");
        hc->cur_limit_mode = 1;
        hc->cur_limit_supported = 1;
    } else {
        static const char *const cur_nodes[] = {
            "/sys/class/power_supply/battery/constant_charge_current_max",
            "/sys/class/power_supply/main/constant_charge_current_max",
            "/sys/class/power_supply/battery/input_current_max",
        };
        for (size_t i = 0; i < sizeof(cur_nodes) / sizeof(cur_nodes[0]); i++) {
            if (is_sysfs_truly_writable(cur_nodes[i])) {
                long v = read_file_long(cur_nodes[i], 0);
                snprintf(hc->cur_max_path, sizeof(hc->cur_max_path), "%s", cur_nodes[i]);
                hc->stock_charge_max_ua = compute_stock_charge_hwm_ua(hc->stock_charge_max_ua, 0, v);
                hc->cur_limit_mode = 2;
                hc->cur_limit_supported = 1;
                break;
            }
        }
    }
}

static int is_valid_home_launcher(const char *pkg) {
    if (!pkg || !pkg[0] || !strchr(pkg, '.')) return 0;
    if (strcmp(pkg, "com.android.settings") == 0) return 0;
    if (strcmp(pkg, "android") == 0) return 0;
    return 1;
}

static void detect_home_and_ime(char *home_out, size_t home_sz, char *ime_out, size_t ime_sz) {
    if (home_out && home_sz > 0) home_out[0] = '\0';
    if (ime_out && ime_sz > 0) ime_out[0] = '\0';
    if (home_out && home_sz > 0) {
        DynBuf hout;
        db_init(&hout, 256);
        char *hargv[] = {
            "cmd", "package", "resolve-activity", "--brief",
            "-a", "android.intent.action.MAIN", "-c", "android.intent.category.HOME", NULL
        };
        if (run_exec_capture_timeout("/system/bin/cmd", hargv, &hout, 8) == 0 && hout.data) {
            for (char *ln = hout.data; ln && *ln;) {
                char *nl = strchr(ln, '\n');
                if (nl) *nl = '\0';
                char *sl = strchr(ln, '/');
                if (sl && sl > ln) {
                    *sl = '\0';
                    char *p = ln;
                    while (*p == ' ' || *p == '\t') p++;
                    if (is_valid_home_launcher(p)) {
                        snprintf(home_out, home_sz, "%s", p);
                        break;
                    }
                }
                ln = nl ? (nl + 1) : NULL;
            }
        }
        db_free(&hout);
    }
    if (ime_out && ime_sz > 0) {
        DynBuf iout;
        db_init(&iout, 256);
        char *iargv[] = {"settings", "get", "secure", "default_input_method", NULL};
        if (run_exec_capture_timeout("/system/bin/settings", iargv, &iout, 8) == 0 && iout.data) {
            char *p = iout.data;
            while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
            char *nl = strchr(p, '\n');
            if (nl) *nl = '\0';
            char *sl = strchr(p, '/');
            if (sl) *sl = '\0';
            size_t len = strlen(p);
            while (len > 0 && (p[len - 1] == '\r' || p[len - 1] == ' ' || p[len - 1] == '\t')) {
                p[--len] = '\0';
            }
            if (strcmp(p, "null") != 0 && strchr(p, '.')) {
                snprintf(ime_out, ime_sz, "%s", p);
            }
        }
        db_free(&iout);
    }
}

static char g_dyn_home[MAX_PKG_LEN] = {0};
static char g_dyn_ime[MAX_PKG_LEN] = {0};
static time_t g_dyn_hi_ts = 0;

static void refresh_home_ime_cached(int force) {
    time_t now = time(NULL);
    pthread_mutex_lock(&g_cache_mu);
    int fresh = (!force && g_dyn_hi_ts > 0 && (now - g_dyn_hi_ts) < 60);
    pthread_mutex_unlock(&g_cache_mu);
    if (fresh) return;

    char h[MAX_PKG_LEN] = {0}, im[MAX_PKG_LEN] = {0};
    detect_home_and_ime(h, sizeof(h), im, sizeof(im));
    pthread_mutex_lock(&g_cache_mu);
    snprintf(g_dyn_home, sizeof(g_dyn_home), "%s", h);
    snprintf(g_dyn_ime, sizeof(g_dyn_ime), "%s", im);
    g_dyn_hi_ts = time(NULL);
    pthread_mutex_unlock(&g_cache_mu);
}

static void init_hw_caps(HwCaps *hc) {
    memset(hc, 0, sizeof(*hc));
    hc->cpu_zone = -1;
    hc->skin_zone = -1;
    hc->current_invert = -1;
    hc->current_div = 1000;
    hc->gpu_freq_div = 1000000;

    struct utsname u;
    if (uname(&u) == 0) {
        snprintf(hc->kernel_version, sizeof(hc->kernel_version), "%.127s", u.release);
        hc->is_flow_kernel = (strstr(u.release, "Flow") != NULL);
    }

    static const char *const dev_props[] = {
        "ro.product.vendor.device", "ro.product.device",
        "ro.build.product", "ro.product.system.device"
    };
    for (size_t i = 0; i < sizeof(dev_props) / sizeof(dev_props[0]); i++) {
        char d[64] = {0};
        get_prop_str(dev_props[i], d, sizeof(d), "");
        if (d[0]) {
            if (!hc->device[0]) snprintf(hc->device, sizeof(hc->device), "%s", d);
            if (is_miatoll_name(d)) hc->is_miatoll = 1;
        }
    }
    if (!hc->device[0]) snprintf(hc->device, sizeof(hc->device), "unknown");
    if (hc->is_miatoll) hc->current_invert = 1;

    char sdk_buf[16] = {0};
    get_prop_str("ro.build.version.sdk", sdk_buf, sizeof(sdk_buf), "0");
    hc->sdk_int = atoi(sdk_buf);

    FILE *mf = fopen("/proc/meminfo", "r");
    if (mf) {
        char line[128];
        long mt = 0;
        while (fgets(line, sizeof(line), mf)) {
            if (sscanf(line, "MemTotal: %ld kB", &mt) == 1) break;
        }
        fclose(mf);
        hc->mem_total_mb = mt / 1024;
    }

    detect_home_and_ime(hc->home_launcher, sizeof(hc->home_launcher), hc->ime_pkg, sizeof(hc->ime_pkg));

    /* CPU clusters sorted by policy_id */
    for (int pid = 0; pid < 32 && hc->cluster_count < MAX_CLUSTERS; pid++) {
        char pdir[96], fpath[160];
        snprintf(pdir, sizeof(pdir), "/sys/devices/system/cpu/cpufreq/policy%d", pid);
        snprintf(fpath, sizeof(fpath), "%s/scaling_governor", pdir);
        if (access(fpath, R_OK) != 0) continue;

        ClusterInfo *ci = &hc->clusters[hc->cluster_count];
        ci->policy_id = pid;
        snprintf(ci->dir, sizeof(ci->dir), "%s", pdir);
        snprintf(fpath, sizeof(fpath), "%s/related_cpus", pdir);
        if (read_file_str(fpath, ci->cpus_str, sizeof(ci->cpus_str)) != 0 || !ci->cpus_str[0]) {
            snprintf(fpath, sizeof(fpath), "%s/affected_cpus", pdir);
            if (read_file_str(fpath, ci->cpus_str, sizeof(ci->cpus_str)) != 0 || !ci->cpus_str[0]) {
                snprintf(ci->cpus_str, sizeof(ci->cpus_str), "%d", pid);
            }
        }
        for (char *sp = ci->cpus_str; *sp; sp++) {
            if (*sp == ' ') *sp = ',';
        }
        snprintf(fpath, sizeof(fpath), "%s/scaling_available_governors", pdir);
        read_file_str(fpath, ci->avail_govs, sizeof(ci->avail_govs));
        snprintf(fpath, sizeof(fpath), "%s/scaling_available_frequencies", pdir);
        read_file_str(fpath, ci->avail_freqs, sizeof(ci->avail_freqs));
        ci->opp_count = parse_opps(ci->avail_freqs, ci->opps, MAX_OPPS);

        snprintf(fpath, sizeof(fpath), "%s/scaling_governor", pdir);
        read_file_str(fpath, ci->stock_gov, sizeof(ci->stock_gov));
        snprintf(fpath, sizeof(fpath), "%s/scaling_min_freq", pdir);
        ci->stock_min = read_file_long(fpath, 0);
        snprintf(fpath, sizeof(fpath), "%s/scaling_max_freq", pdir);
        ci->stock_max = read_file_long(fpath, 0);
        hc->cluster_count++;
    }
    hc->little_idx = 0;
    hc->big_idx = (hc->cluster_count > 1) ? (hc->cluster_count - 1) : 0;
    if (hc->cluster_count > 0) {
        char ctmp[32];
        snprintf(ctmp, sizeof(ctmp), "%s", hc->clusters[hc->little_idx].cpus_str);
        /* Condense "0,1,2,3,4,5" into "0-5" if contiguous */
        if (strchr(ctmp, ',') != NULL && strchr(ctmp, '-') == NULL) {
            unsigned int m = parse_cpu_list_mask(ctmp);
            int lo = -1, hi = -1, holes = 0;
            for (int c = 0; c < 16; c++) {
                if (m & (1U << (unsigned)c)) {
                    if (lo < 0) lo = c;
                    hi = c;
                } else if (lo >= 0 && hi == c - 1) {
                    /* check if any higher bit exists */
                    if (m >> (unsigned)c) holes = 1;
                }
            }
            if (!holes && lo >= 0 && hi > lo) {
                snprintf(ctmp, sizeof(ctmp), "%d-%d", lo, hi);
            }
        }
        snprintf(hc->little_label, sizeof(hc->little_label), "LITTLE (CPU %s)", ctmp);
        if (hc->cluster_count > 1) {
            char btmp[32];
            snprintf(btmp, sizeof(btmp), "%s", hc->clusters[hc->big_idx].cpus_str);
            unsigned int bm = parse_cpu_list_mask(btmp);
            hc->big_cpu_mask = bm;
            if (strchr(btmp, ',') != NULL && strchr(btmp, '-') == NULL) {
                int lo = -1, hi = -1, holes = 0;
                for (int c = 0; c < 16; c++) {
                    if (bm & (1U << (unsigned)c)) {
                        if (lo < 0) lo = c;
                        hi = c;
                    } else if (lo >= 0 && hi == c - 1 && (bm >> (unsigned)c)) {
                        holes = 1;
                    }
                }
                if (!holes && lo >= 0 && hi > lo) snprintf(btmp, sizeof(btmp), "%d-%d", lo, hi);
            }
            snprintf(hc->big_label, sizeof(hc->big_label), "%s (CPU %s)",
                     (hc->cluster_count >= 3) ? "Prime" : "BIG", btmp);
        } else {
            snprintf(hc->big_label, sizeof(hc->big_label), "BIG Cluster");
        }
        unsigned int lm = parse_cpu_list_mask(hc->clusters[hc->little_idx].cpus_str);
        int lcnt = 0;
        for (int c = 0; c < 16; c++) {
            if (lm & (1U << (unsigned)c)) lcnt++;
        }
        if (lcnt >= 3 && (lm & 3U) == 3U) snprintf(hc->bg_cpuset_game, sizeof(hc->bg_cpuset_game), "0-1");
        else if (lm & 1U) snprintf(hc->bg_cpuset_game, sizeof(hc->bg_cpuset_game), "0");
    } else {
        snprintf(hc->little_label, sizeof(hc->little_label), "LITTLE Cluster");
        snprintf(hc->big_label, sizeof(hc->big_label), "BIG Cluster");
    }

    probe_gpu(hc);
    probe_io_block(hc);
    read_file_str("/proc/sys/net/ipv4/tcp_available_congestion_control", hc->tcp_avail, sizeof(hc->tcp_avail));
    read_file_str("/proc/sys/net/ipv4/tcp_congestion_control", hc->stock_tcp_cc, sizeof(hc->stock_tcp_cc));

    probe_screen_nodes(hc);
    hc->cpu_zone = find_cpu_thermal_zone();
    hc->skin_zone = find_skin_thermal_zone();
    probe_power_nodes(hc);

    static const char *const umin_c[] = {"/dev/cpuctl/top-app/cpu.uclamp.min", "/sys/fs/cgroup/top-app/cpu.uclamp.min"};
    static const char *const ulat_c[] = {"/dev/cpuctl/top-app/cpu.uclamp.latency_sensitive", "/sys/fs/cgroup/top-app/cpu.uclamp.latency_sensitive"};
    static const char *const ubg_c[]  = {"/dev/cpuctl/background/cpu.uclamp.max", "/sys/fs/cgroup/background/cpu.uclamp.max"};
    static const char *const usbg_c[] = {"/dev/cpuctl/system-background/cpu.uclamp.max", "/sys/fs/cgroup/system-background/cpu.uclamp.max"};
    static const char *const cbg_c[]  = {"/dev/cpuset/background/cpus", "/sys/fs/cgroup/background/cpus"};
    static const char *const tap_c[]  = {"/dev/cpuset/top-app/cgroup.procs", "/sys/fs/cgroup/top-app/cgroup.procs"};
    pick_first_writable(umin_c, 2, hc->uclamp_top_min, sizeof(hc->uclamp_top_min));
    pick_first_writable(ulat_c, 2, hc->uclamp_top_lat, sizeof(hc->uclamp_top_lat));
    pick_first_writable(ubg_c, 2, hc->uclamp_bg_max, sizeof(hc->uclamp_bg_max));
    pick_first_writable(usbg_c, 2, hc->uclamp_sysbg_max, sizeof(hc->uclamp_sysbg_max));
    pick_first_writable(cbg_c, 2, hc->cpuset_bg_cpus, sizeof(hc->cpuset_bg_cpus));
    snprintf(hc->top_app_procs, sizeof(hc->top_app_procs), "%s",
             (access(tap_c[0], R_OK) == 0) ? tap_c[0] : tap_c[1]);

    int total_cores = 0;
    for (int i = 0; i < 16; i++) {
        char cp[64];
        snprintf(cp, sizeof(cp), "/sys/devices/system/cpu/cpu%d", i);
        if (access(cp, F_OK) == 0) total_cores = i + 1;
        else break;
    }
    if (total_cores <= 0) total_cores = 8;
    hc->cpu_core_count = total_cores;

    char topo_cores[24] = {0};
    if (hc->cluster_count > 0) {
        size_t pos = 0;
        for (int k = 0; k < hc->cluster_count && pos + 6 < sizeof(topo_cores); k++) {
            unsigned int cm = parse_cpu_list_mask(hc->clusters[k].cpus_str);
            int ccnt = 0;
            for (int c = 0; c < 16; c++) {
                if (cm & (1U << (unsigned)c)) ccnt++;
            }
            if (ccnt > 0) {
                pos += (size_t)snprintf(topo_cores + pos, sizeof(topo_cores) - pos,
                                        "%s%d", (pos > 0) ? "+" : "", ccnt);
            }
        }
    }
    if (!topo_cores[0]) snprintf(topo_cores, sizeof(topo_cores), "%d", total_cores);
    char soc_model[64] = {0};
    get_prop_str("ro.soc.model", soc_model, sizeof(soc_model), "");
    if (!soc_model[0]) get_prop_str("ro.hardware.chipname", soc_model, sizeof(soc_model), "");
    if (soc_model[0]) {
        snprintf(hc->cpu_topo, sizeof(hc->cpu_topo), "%.20s \xE2\x80\xA2 %.20s", soc_model, topo_cores);
    } else {
        snprintf(hc->cpu_topo, sizeof(hc->cpu_topo), "%.40s", topo_cores);
    }

    static const char *const th_svcs[] = {"thermal-engine", "vendor.thermal-engine", "mi_thermald"};
    for (size_t i = 0; i < sizeof(th_svcs) / sizeof(th_svcs[0]); i++) {
        char pk[96], pv[PROP_VALUE_MAX];
        snprintf(pk, sizeof(pk), "init.svc.%s", th_svcs[i]);
        get_prop_str(pk, pv, sizeof(pv), "");
        if (pv[0]) {
            snprintf(hc->thermal_svc, sizeof(hc->thermal_svc), "%s", th_svcs[i]);
            break;
        }
    }
    probe_f2fs(hc);

    if (access(SCHED_UPMIG, W_OK) == 0 && access(SCHED_DNMIG, W_OK) == 0) {
        char mb[64] = {0};
        if (read_file_str(SCHED_UPMIG, mb, sizeof(mb)) == 0 && mb[0] &&
            strchr(mb, ' ') == NULL && strchr(mb, '\t') == NULL) {
            hc->has_sched_migrate = 1;
        }
    }
    hc->has_sched_lib = (access(SCHED_LIB_NAME, W_OK) == 0 && access(SCHED_LIB_MASK, W_OK) == 0);
    hc->has_ddr_l3 = (access(DDR_LAT0_MIN, W_OK) == 0);

    hc->kcal_available = (access(KCAL_DIR, F_OK) == 0);
    hc->rro_available = (hc->sdk_int == 0 || hc->sdk_int >= 31);
    hc->game_mode_supported = (hc->sdk_int == 0 || hc->sdk_int >= 31);
    hc->game_downscale_supported = (hc->sdk_int == 0 || hc->sdk_int >= 33);
    hc->soft_hib_native = (hc->sdk_int == 0 || hc->sdk_int >= 35);
}

static void pin_daemon_little_cpus(const HwCaps *hc) {
    if (!hc || hc->cluster_count <= 0 || hc->cpu_core_count <= 1) return;
    if (hc->little_idx < 0 || hc->little_idx >= hc->cluster_count) return;
    const ClusterInfo *cl = &hc->clusters[hc->little_idx];
    char cpus_buf[64] = {0};
    char fpath[160];
    snprintf(fpath, sizeof(fpath), "%s/related_cpus", cl->dir);
    if (read_file_str(fpath, cpus_buf, sizeof(cpus_buf)) != 0 || !cpus_buf[0]) {
        snprintf(fpath, sizeof(fpath), "%s/affected_cpus", cl->dir);
        if (read_file_str(fpath, cpus_buf, sizeof(cpus_buf)) != 0 || !cpus_buf[0]) {
            snprintf(cpus_buf, sizeof(cpus_buf), "%s", cl->cpus_str);
        }
    }
    unsigned int mask = parse_cpu_list_mask(cpus_buf);
    if (mask == 0) return;
    cpu_set_t cset;
    CPU_ZERO(&cset);
    int cnt = 0;
    for (int c = 0; c < 32 && c < CPU_SETSIZE; c++) {
        if (mask & (1U << (unsigned int)c)) {
            CPU_SET(c, &cset);
            cnt++;
        }
    }
    if (cnt > 0 && cnt < hc->cpu_core_count) {
        (void)sched_setaffinity(0, sizeof(cset), &cset);
    }
}

static void env_safe_copy(const char *src, char *dst, size_t sz) {
    if (!dst || sz == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t j = 0;
    for (size_t i = 0; src[i] && j + 1 < sz; i++) {
        char c = src[i];
        if (c == '\'' || c == '\n' || c == '\r') continue;
        dst[j++] = c;
    }
    dst[j] = '\0';
}

static void write_hw_caps_env(const HwCaps *hc) {
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "%s.tmp", HW_CAPS_ENV_PATH);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    const ClusterInfo *cl = (hc->cluster_count > 0) ? &hc->clusters[hc->little_idx] : NULL;
    const ClusterInfo *cb = (hc->cluster_count > 1 && hc->big_idx != hc->little_idx)
                                ? &hc->clusters[hc->big_idx] : NULL;
    char s_dev[64], s_llbl[48], s_blbl[48], s_glbl[48], s_hla[128], s_ime[128], s_csw[64];
    char s_thsvc[48], s_f2fs[128];
    env_safe_copy(hc->device, s_dev, sizeof(s_dev));
    env_safe_copy(hc->little_label, s_llbl, sizeof(s_llbl));
    env_safe_copy(hc->big_label, s_blbl, sizeof(s_blbl));
    env_safe_copy(hc->gpu_label, s_glbl, sizeof(s_glbl));
    env_safe_copy(hc->home_launcher, s_hla, sizeof(s_hla));
    env_safe_copy(hc->ime_pkg, s_ime, sizeof(s_ime));
    env_safe_copy(hc->chg_sw_label, s_csw, sizeof(s_csw));
    env_safe_copy(hc->thermal_svc, s_thsvc, sizeof(s_thsvc));
    env_safe_copy(hc->f2fs_sysfs_dir, s_f2fs, sizeof(s_f2fs));

    const char *cur_mode_str = (hc->cur_limit_mode == 1) ? "qcom_restrict"
                               : ((hc->cur_limit_mode == 2) ? "sysfs_fcc" : "none");
    fprintf(f,
            "DEVICE_NAME='%s'\nIS_MIATOLL=%d\nIS_FLOW_KERNEL=%d\nSDK_INT=%d\nMEM_TOTAL_MB=%ld\n"
            "CPU_CLUSTERS=%d\nCPU_CORE_COUNT=%d\nCPU_LITTLE_DIR='%s'\nCPU_BIG_DIR='%s'\n"
            "CPU_LITTLE_LABEL='%s'\nCPU_BIG_LABEL='%s'\n"
            "GPU_AVAILABLE=%d\nGPU_BACKEND='%s'\nGPU_LABEL='%s'\n"
            "GPU_GOV_PATH='%s'\nGPU_MIN_PATH='%s'\nGPU_MAX_PATH='%s'\nGPU_CUR_PATH='%s'\nGPU_FREQ_DIV=%ld\nHAS_KGSL_KNOBS=%d\n"
            "IO_SCHED_PATH='%s'\nIO_WBT_PATH='%s'\n"
            "BACKLIGHT_PATH='%s'\nDRM_DPMS_PATH='%s'\n"
            "CHG_SW_PATH='%s'\nCHG_SW_EN='%s'\nCHG_SW_DIS='%s'\nCHG_SW_LABEL='%s'\nBYPASS_SUPPORTED=%d\n"
            "CUR_MAX_PATH='%s'\nCUR_EN_PATH='%s'\nCUR_LIMIT_MODE='%s'\nCUR_LIMIT_SUPPORTED=%d\nSTOCK_CHARGE_MAX_UA=%ld\n"
            "CUR_INVERT=%d\nCUR_DIV=%ld\nCPUSET_BG_CPUS='%s'\nTOP_APP_PROCS='%s'\n"
            "THERMAL_SVC='%s'\nF2FS_AVAILABLE=%d\nF2FS_SYSFS_DIR='%s'\n"
            "KCAL_AVAILABLE=%d\nRRO_AVAILABLE=%d\nHOME_LAUNCHER='%s'\nIME_PKG='%s'\n"
            "GAME_MODE_SUPPORTED=%d\nGAME_DOWNSCALE_SUPPORTED=%d\nSOFT_HIB_NATIVE=%d\n",
            s_dev, hc->is_miatoll, hc->is_flow_kernel, hc->sdk_int, hc->mem_total_mb,
            hc->cluster_count, hc->cpu_core_count, cl ? cl->dir : "", cb ? cb->dir : "",
            s_llbl, s_blbl,
            hc->gpu_available, hc->gpu_backend, s_glbl,
            hc->gpu_gov_path, hc->gpu_min_path, hc->gpu_max_path, hc->gpu_cur_path, hc->gpu_freq_div, hc->has_kgsl_knobs,
            hc->io_sched_path, hc->io_wbt_path,
            hc->backlight_path, hc->drm_dpms_path,
            hc->chg_sw_path, hc->chg_sw_en, hc->chg_sw_dis, s_csw, hc->bypass_supported,
            hc->cur_max_path, hc->cur_en_path, cur_mode_str, hc->cur_limit_supported, hc->stock_charge_max_ua,
            hc->current_invert, hc->current_div, hc->cpuset_bg_cpus, hc->top_app_procs,
            s_thsvc, hc->f2fs_available, s_f2fs,
            hc->kcal_available, hc->rro_available, s_hla, s_ime,
            hc->game_mode_supported, hc->game_downscale_supported, hc->soft_hib_native);
    fclose(f);
    chmod(tmp, 0644);
    rename(tmp, HW_CAPS_ENV_PATH);
}

static void snapshot_stock_tuning(const HwCaps *hc) {
    if (access(STOCK_TUNING_PATH, F_OK) == 0) return;
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "%s.tmp", STOCK_TUNING_PATH);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    const ClusterInfo *cl = (hc->cluster_count > 0) ? &hc->clusters[hc->little_idx] : NULL;
    const ClusterInfo *cb = (hc->cluster_count > 1) ? &hc->clusters[hc->big_idx] : NULL;
    fprintf(f,
            "cpu_little_gov=%s\ncpu_little_min=%ld\ncpu_little_max=%ld\n"
            "cpu_big_gov=%s\ncpu_big_min=%ld\ncpu_big_max=%ld\n"
            "gpu_gov=%s\ngpu_min=%ld\ngpu_max=%ld\n"
            "io_sched=%s\ntcp_cc=%s\n",
            cl ? cl->stock_gov : "", cl ? cl->stock_min : 0, cl ? cl->stock_max : 0,
            cb ? cb->stock_gov : "", cb ? cb->stock_min : 0, cb ? cb->stock_max : 0,
            hc->stock_gpu_gov, hc->stock_gpu_min, hc->stock_gpu_max,
            hc->stock_io_sched, hc->stock_tcp_cc);
    fclose(f);
    chmod(tmp, 0644);
    rename(tmp, STOCK_TUNING_PATH);
}

static long read_vmstat_long(const char *key) {
    FILE *f = fopen("/proc/vmstat", "r");
    if (!f) return -1;
    char line[128];
    size_t klen = strlen(key);
    long val = -1;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, key, klen) == 0 && (line[klen] == ' ' || line[klen] == '\t')) {
            val = atol(line + klen + 1);
            break;
        }
    }
    fclose(f);
    return val;
}

static void json_escape(const char *in, char *out, size_t out_sz) {
    if (!out || out_sz == 0) return;
    if (!in) { out[0] = '\0'; return; }
    size_t j = 0;
    for (size_t i = 0; in[i] && j + 4 < out_sz; i++) {
        unsigned char c = (unsigned char)in[i];
        if (c == '"' || c == '\\') {
            out[j++] = '\\';
            out[j++] = (char)c;
        } else if (c < 0x20) {
            out[j++] = ' ';
        } else {
            out[j++] = (char)c;
        }
    }
    out[j] = '\0';
}

static void fput_json_str(FILE *f, const char *s) {
    fputc('"', f);
    if (s) {
        for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
            unsigned char c = *p;
            if (c == '"' || c == '\\') {
                fputc('\\', f);
                fputc((char)c, f);
            } else if (c == '\n') {
                fputs("\\n", f);
            } else if (c == '\r') {
                fputs("\\r", f);
            } else if (c == '\t') {
                fputs("\\t", f);
            } else if (c < 0x20) {
                fprintf(f, "\\u%04x", (unsigned int)c);
            } else {
                fputc((char)c, f);
            }
        }
    }
    fputc('"', f);
}

typedef struct {
    int bypass_charging;
    int charge_limit_enabled;
    int charge_limit_stop;
    int charge_limit_resume;
    int charge_temp_limit_enabled;
    double charge_temp_limit_c;
    long charge_current_limit_ma;
    int auto_bypass_game;
    int bypass_notify;
    int charge_full_notify;
    int charge_limit_notify;
    int bypass_auto_off_unplug;
    int temp_warn_enabled;
    double temp_warn_c;
    char ui_lang[8];

    int game_booster_enabled;
    char game_mode_level[32];
    int game_auto_dnd;
    int game_lock_brightness;
    int game_thermal_unlock;
    int game_net_boost;

    char kernel_profile[32];
    char kcal_preset[32];
    int mobile_data_always_on;
    char anim_scale[16];
    char scroll_mode[32];
    char touch_slop_mode[32];
    int disable_blurs;
    int auto_restrict_bg;
    int app_freezer;

    int battery_saver_enabled;
    char battery_saver_level[16];
    int battery_saver_auto_enabled;
    int battery_saver_auto_pct;
    int battery_saver_agg_doze;

    int hibernator_enabled;
    char hibernator_mode[16];
    int hibernator_delay_min;
    int hibernator_skip_media;

    int auto_sleep_enabled;
    char auto_sleep_start[8];
    char auto_sleep_end[8];
    int auto_sleep_radios;

    int recycle_bin_enabled;
    int clean_sched_enabled;
    int clean_sched_days;
    int f2fs_idle_gc_enabled;
    int firewall_enabled;
    int adblock_enabled;
    char adblock_mode[16];
    char adblock_dns_host[256];
    time_t mtime;
    long mtime_nsec;
    unsigned long ino;
} FlowConfig;

typedef struct {
    char pkgs[MAX_GAMES][MAX_PKG_LEN];
    char profiles[MAX_GAMES][24];
    int count;
    time_t mtime;
} GameList;

static void normalize_game_profile(const char *in, char *out, size_t out_sz, const char *fallback) {
    if (in && strcmp(in, "max") == 0) {
        snprintf(out, out_sz, "competitive");
    } else if (in && (strcmp(in, "lite") == 0 || strcmp(in, "balanced_plus") == 0 ||
                      strcmp(in, "competitive") == 0)) {
        snprintf(out, out_sz, "%s", in);
    } else {
        snprintf(out, out_sz, "%s", fallback ? fallback : "balanced_plus");
    }
}

static void init_default_config(FlowConfig *c) {
    memset(c, 0, sizeof(*c));
    c->bypass_charging = 0;
    c->charge_limit_enabled = 0;
    c->charge_limit_stop = 80;
    c->charge_limit_resume = 70;
    c->charge_temp_limit_enabled = 1;
    c->charge_temp_limit_c = 42.0;
    c->charge_current_limit_ma = 0;
    c->auto_bypass_game = 1;
    c->bypass_notify = 1;
    c->charge_full_notify = 1;
    c->charge_limit_notify = 1;
    c->bypass_auto_off_unplug = 1;
    c->temp_warn_enabled = 1;
    c->temp_warn_c = 43.0;
    snprintf(c->ui_lang, sizeof(c->ui_lang), "en");
    c->game_booster_enabled = 1;
    c->recycle_bin_enabled = 1;
    c->clean_sched_enabled = 0;
    c->clean_sched_days = 7;
    c->f2fs_idle_gc_enabled = 0;
    c->firewall_enabled = 0;
    c->adblock_enabled = 0;
    snprintf(c->adblock_mode, sizeof(c->adblock_mode), "dns");
    snprintf(c->adblock_dns_host, sizeof(c->adblock_dns_host), "dns.adguard-dns.com");
    snprintf(c->game_mode_level, sizeof(c->game_mode_level), "balanced_plus");
    c->game_auto_dnd = 0;
    c->game_lock_brightness = 1;
    c->game_thermal_unlock = 0;
    c->game_net_boost = 1;
    snprintf(c->kernel_profile, sizeof(c->kernel_profile), "flow_default");
    snprintf(c->kcal_preset, sizeof(c->kcal_preset), "stock");
    c->mobile_data_always_on = 1;
    snprintf(c->anim_scale, sizeof(c->anim_scale), "1.0");
    snprintf(c->scroll_mode, sizeof(c->scroll_mode), "stock");
    snprintf(c->touch_slop_mode, sizeof(c->touch_slop_mode), "stock");
    c->disable_blurs = 0;
    c->auto_restrict_bg = 1;
    c->app_freezer = 1;
    c->battery_saver_enabled = 0;
    snprintf(c->battery_saver_level, sizeof(c->battery_saver_level), "daily");
    c->battery_saver_auto_enabled = 0;
    c->battery_saver_auto_pct = 20;
    c->battery_saver_agg_doze = 1;
    c->hibernator_enabled = 0;
    snprintf(c->hibernator_mode, sizeof(c->hibernator_mode), "deep");
    c->hibernator_delay_min = 3;
    c->hibernator_skip_media = 1;
    c->auto_sleep_enabled = 0;
    snprintf(c->auto_sleep_start, sizeof(c->auto_sleep_start), "23:00");
    snprintf(c->auto_sleep_end, sizeof(c->auto_sleep_end), "06:00");
    c->auto_sleep_radios = 0;
}

static int is_valid_hhmm(const char *s) {
    if (!s || strlen(s) != 5 || s[2] != ':') return 0;
    if (!isdigit((unsigned char)s[0]) || !isdigit((unsigned char)s[1]) ||
        !isdigit((unsigned char)s[3]) || !isdigit((unsigned char)s[4])) return 0;
    int hh = (s[0] - '0') * 10 + (s[1] - '0');
    int mm = (s[3] - '0') * 10 + (s[4] - '0');
    return (hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59);
}

static int parse_hhmm_minutes(const char *s, int def_min) {
    if (!is_valid_hhmm(s)) return def_min;
    int hh = (s[0] - '0') * 10 + (s[1] - '0');
    int mm = (s[3] - '0') * 10 + (s[4] - '0');
    return hh * 60 + mm;
}

static int is_in_sleep_window(time_t now, const char *start_s, const char *end_s) {
    int sm = parse_hhmm_minutes(start_s, 23 * 60);
    int em = parse_hhmm_minutes(end_s, 6 * 60);
    if (sm == em) return 0;
    struct tm lt;
    if (localtime_r(&now, &lt) == NULL) return 0;
    int cm = lt.tm_hour * 60 + lt.tm_min;
    if (sm < em) return (cm >= sm && cm < em);
    return (cm >= sm || cm < em);
}

static double parse_finite_double(const char *s, double fallback) {
    if (!s || !s[0]) return fallback;
    char *end = NULL;
    double val = strtod(s, &end);
    if (end == s || !isfinite(val)) return fallback;
    return val;
}

static void sanitize_adblock_dns_host(const char *in, char *out, size_t out_sz) {
    const char *def = "dns.adguard-dns.com";
    if (!out || out_sz == 0) return;
    if (!in || !in[0]) {
        snprintf(out, out_sz, "%s", def);
        return;
    }
    char tmp[256];
    size_t len = strlen(in);
    if (len < 3 || len > 253 || len >= sizeof(tmp) || len >= out_sz) {
        snprintf(out, out_sz, "%s", def);
        return;
    }
    int has_dot = 0;
    int tld_has_alpha = 0;
    size_t label_len = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)in[i];
        if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
        if (c == '.') {
            if (label_len == 0 || label_len > 63 || tmp[i - 1] == '-') {
                snprintf(out, out_sz, "%s", def);
                return;
            }
            has_dot = 1;
            tld_has_alpha = 0;
            label_len = 0;
            tmp[i] = '.';
        } else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            if (label_len >= 63) {
                snprintf(out, out_sz, "%s", def);
                return;
            }
            if (c >= 'a' && c <= 'z') tld_has_alpha = 1;
            label_len++;
            tmp[i] = (char)c;
        } else if (c == '-') {
            if (label_len == 0 || label_len >= 63) {
                snprintf(out, out_sz, "%s", def);
                return;
            }
            label_len++;
            tmp[i] = '-';
        } else {
            snprintf(out, out_sz, "%s", def);
            return;
        }
    }
    if (!has_dot || !tld_has_alpha || label_len == 0 || label_len > 63 || tmp[len - 1] == '-') {
        snprintf(out, out_sz, "%s", def);
        return;
    }
    tmp[len] = '\0';
    snprintf(out, out_sz, "%s", tmp);
}

static int maybe_reload_config(FlowConfig *c, int force) {
    struct stat st;
    if (stat(CONF_PATH, &st) != 0) {
        if (force) init_default_config(c);
        return force ? 1 : 0;
    }
    if (!force && st.st_mtime == c->mtime &&
        st.st_mtim.tv_nsec == c->mtime_nsec &&
        (unsigned long)st.st_ino == c->ino) return 0;

    init_default_config(c);
    c->mtime = st.st_mtime;
    c->mtime_nsec = st.st_mtim.tv_nsec;
    c->ino = (unsigned long)st.st_ino;

    FILE *f = fopen(CONF_PATH, "r");
    if (!f) return 1;
    int saw_adblock_mode = 0;
    char line[512];
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\0') continue;
        char *eq = strchr(p, '=');
        if (!eq) continue;
        *eq = '\0';
        char *k = p;
        char *v = eq + 1;
        char *end = v + strlen(v);
        while (end > v && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t')) {
            *--end = '\0';
        }
        if (strcmp(k, "bypass_charging") == 0) c->bypass_charging = atoi(v) != 0;
        else if (strcmp(k, "charge_limit_enabled") == 0) c->charge_limit_enabled = atoi(v) != 0;
        else if (strcmp(k, "charge_limit_stop") == 0) c->charge_limit_stop = atoi(v);
        else if (strcmp(k, "charge_limit_resume") == 0) c->charge_limit_resume = atoi(v);
        else if (strcmp(k, "charge_temp_limit_enabled") == 0) c->charge_temp_limit_enabled = atoi(v) != 0;
        else if (strcmp(k, "charge_temp_limit_c") == 0) c->charge_temp_limit_c = parse_finite_double(v, 42.0);
        else if (strcmp(k, "charge_current_limit_ma") == 0) c->charge_current_limit_ma = atol(v);
        else if (strcmp(k, "auto_bypass_game") == 0) c->auto_bypass_game = atoi(v) != 0;
        else if (strcmp(k, "bypass_notify") == 0) c->bypass_notify = atoi(v) != 0;
        else if (strcmp(k, "charge_full_notify") == 0) c->charge_full_notify = atoi(v) != 0;
        else if (strcmp(k, "charge_limit_notify") == 0) c->charge_limit_notify = atoi(v) != 0;
        else if (strcmp(k, "bypass_auto_off_unplug") == 0) c->bypass_auto_off_unplug = atoi(v) != 0;
        else if (strcmp(k, "temp_warn_enabled") == 0) c->temp_warn_enabled = atoi(v) != 0;
        else if (strcmp(k, "temp_warn_c") == 0) c->temp_warn_c = parse_finite_double(v, 43.0);
        else if (strcmp(k, "ui_lang") == 0) snprintf(c->ui_lang, sizeof(c->ui_lang), "%.7s", v);
        else if (strcmp(k, "game_booster_enabled") == 0) c->game_booster_enabled = atoi(v) != 0;
        else if (strcmp(k, "game_mode_level") == 0) normalize_game_profile(v, c->game_mode_level, sizeof(c->game_mode_level), "balanced_plus");
        else if (strcmp(k, "game_auto_dnd") == 0) c->game_auto_dnd = atoi(v) != 0;
        else if (strcmp(k, "game_lock_brightness") == 0) c->game_lock_brightness = atoi(v) != 0;
        else if (strcmp(k, "game_thermal_unlock") == 0) c->game_thermal_unlock = atoi(v) != 0;
        else if (strcmp(k, "game_net_boost") == 0) c->game_net_boost = atoi(v) != 0;
        else if (strcmp(k, "kernel_profile") == 0) snprintf(c->kernel_profile, sizeof(c->kernel_profile), "%.31s", v);
        else if (strcmp(k, "kcal_preset") == 0) snprintf(c->kcal_preset, sizeof(c->kcal_preset), "%.31s", v);
        else if (strcmp(k, "mobile_data_always_on") == 0) c->mobile_data_always_on = atoi(v) != 0;
        else if (strcmp(k, "anim_scale") == 0) snprintf(c->anim_scale, sizeof(c->anim_scale), "%.15s", v);
        else if (strcmp(k, "scroll_mode") == 0) snprintf(c->scroll_mode, sizeof(c->scroll_mode), "%.31s", v);
        else if (strcmp(k, "touch_slop_mode") == 0) snprintf(c->touch_slop_mode, sizeof(c->touch_slop_mode), "%.31s", v);
        else if (strcmp(k, "disable_blurs") == 0) c->disable_blurs = atoi(v) != 0;
        else if (strcmp(k, "auto_restrict_bg") == 0) c->auto_restrict_bg = atoi(v) != 0;
        else if (strcmp(k, "app_freezer") == 0) c->app_freezer = atoi(v) != 0;
        else if (strcmp(k, "battery_saver_enabled") == 0) c->battery_saver_enabled = atoi(v) != 0;
        else if (strcmp(k, "battery_saver_level") == 0) snprintf(c->battery_saver_level, sizeof(c->battery_saver_level), "%.15s", v);
        else if (strcmp(k, "battery_saver_auto_enabled") == 0) c->battery_saver_auto_enabled = atoi(v) != 0;
        else if (strcmp(k, "battery_saver_auto_pct") == 0) c->battery_saver_auto_pct = atoi(v);
        else if (strcmp(k, "battery_saver_agg_doze") == 0) c->battery_saver_agg_doze = atoi(v) != 0;
        else if (strcmp(k, "hibernator_enabled") == 0) c->hibernator_enabled = atoi(v) != 0;
        else if (strcmp(k, "hibernator_mode") == 0) snprintf(c->hibernator_mode, sizeof(c->hibernator_mode), "%.15s", v);
        else if (strcmp(k, "hibernator_delay_min") == 0) c->hibernator_delay_min = atoi(v);
        else if (strcmp(k, "hibernator_skip_media") == 0) c->hibernator_skip_media = atoi(v) != 0;
        else if (strcmp(k, "auto_sleep_enabled") == 0) c->auto_sleep_enabled = atoi(v) != 0;
        else if (strcmp(k, "auto_sleep_start") == 0) snprintf(c->auto_sleep_start, sizeof(c->auto_sleep_start), "%.7s", v);
        else if (strcmp(k, "auto_sleep_end") == 0) snprintf(c->auto_sleep_end, sizeof(c->auto_sleep_end), "%.7s", v);
        else if (strcmp(k, "auto_sleep_radios") == 0) c->auto_sleep_radios = atoi(v) != 0;
        else if (strcmp(k, "recycle_bin_enabled") == 0) c->recycle_bin_enabled = atoi(v) != 0;
        else if (strcmp(k, "clean_sched_enabled") == 0) c->clean_sched_enabled = atoi(v) != 0;
        else if (strcmp(k, "clean_sched_days") == 0) {
            int d = atoi(v);
            c->clean_sched_days = (d >= 1 && d <= 30) ? d : 7;
        }
        else if (strcmp(k, "f2fs_idle_gc_enabled") == 0) c->f2fs_idle_gc_enabled = atoi(v) != 0;
        else if (strcmp(k, "firewall_enabled") == 0) c->firewall_enabled = atoi(v) != 0;
        else if (strcmp(k, "adblock_enabled") == 0) c->adblock_enabled = atoi(v) != 0;
        else if (strcmp(k, "adblock_mode") == 0) {
            if (strcmp(v, "dns") == 0 || strcmp(v, "hosts") == 0) {
                snprintf(c->adblock_mode, sizeof(c->adblock_mode), "%s", v);
                saw_adblock_mode = 1;
            } else {
                c->adblock_mode[0] = '\0';
                saw_adblock_mode = 0;
            }
        }
        else if (strcmp(k, "adblock_dns_host") == 0) {
            sanitize_adblock_dns_host(v, c->adblock_dns_host, sizeof(c->adblock_dns_host));
        }
    }
    fclose(f);
    g_cfg_recycle_bin = c->recycle_bin_enabled;

    if (c->charge_limit_stop < 50) c->charge_limit_stop = 50;
    if (c->charge_limit_stop > 99) c->charge_limit_stop = 99;
    if (c->charge_limit_resume < 20) c->charge_limit_resume = 20;
    if (c->charge_limit_resume >= c->charge_limit_stop) {
        c->charge_limit_resume = c->charge_limit_stop - 2;
    }
    if (!isfinite(c->charge_temp_limit_c)) c->charge_temp_limit_c = 42.0;
    if (c->charge_temp_limit_c < 36.0) c->charge_temp_limit_c = 36.0;
    if (c->charge_temp_limit_c > 48.0) c->charge_temp_limit_c = 48.0;
    if (!isfinite(c->temp_warn_c)) c->temp_warn_c = 43.0;
    if (c->temp_warn_c < 38.0) c->temp_warn_c = 38.0;
    if (c->temp_warn_c > 50.0) c->temp_warn_c = 50.0;
    if (c->battery_saver_auto_pct < 10) c->battery_saver_auto_pct = 10;
    if (c->battery_saver_auto_pct > 40) c->battery_saver_auto_pct = 40;
    if (c->hibernator_delay_min < 1) c->hibernator_delay_min = 1;
    if (c->hibernator_delay_min > 30) c->hibernator_delay_min = 30;
    if (strcmp(c->battery_saver_level, "extreme") != 0) {
        snprintf(c->battery_saver_level, sizeof(c->battery_saver_level), "daily");
    }
    if (strcmp(c->hibernator_mode, "soft") != 0) {
        snprintf(c->hibernator_mode, sizeof(c->hibernator_mode), "deep");
    }
    if (!is_valid_hhmm(c->auto_sleep_start)) snprintf(c->auto_sleep_start, sizeof(c->auto_sleep_start), "23:00");
    if (!is_valid_hhmm(c->auto_sleep_end)) snprintf(c->auto_sleep_end, sizeof(c->auto_sleep_end), "06:00");
    if (strcmp(c->ui_lang, "id") != 0) snprintf(c->ui_lang, sizeof(c->ui_lang), "en");
    if (!saw_adblock_mode) {
        snprintf(c->adblock_mode, sizeof(c->adblock_mode), "%s",
                 c->adblock_enabled ? "hosts" : "dns");
    }
    sanitize_adblock_dns_host(c->adblock_dns_host, c->adblock_dns_host, sizeof(c->adblock_dns_host));
    return 1;
}

static int maybe_reload_gamelist(GameList *gl, int force) {
    struct stat st;
    if (stat(GAMELIST_PATH, &st) != 0) {
        if (force) {
            gl->count = 0;
            return 1;
        }
        return 0;
    }
    if (!force && st.st_mtime == gl->mtime) return 0;
    gl->count = 0;
    gl->mtime = st.st_mtime;

    FILE *f = fopen(GAMELIST_PATH, "r");
    if (!f) return 1;
    char line[256];
    while (fgets(line, sizeof(line), f) && gl->count < MAX_GAMES) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\0') continue;
        char *end = p + strlen(p);
        while (end > p && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t')) {
            *--end = '\0';
        }
        if (*p == '\0') continue;
        char *colon = strchr(p, ':');
        if (colon) {
            *colon = '\0';
            normalize_game_profile(colon + 1, gl->profiles[gl->count],
                                   sizeof(gl->profiles[gl->count]), "");
        } else {
            gl->profiles[gl->count][0] = '\0';
        }
        if (*p == '\0' || !is_valid_pkg_name(p) || strstr(p, "..") != NULL) continue;
        snprintf(gl->pkgs[gl->count], MAX_PKG_LEN, "%.127s", p);
        gl->count++;
    }
    fclose(f);
    return 1;
}

typedef struct {
    char status[32];
    char charge_type[32];
    char usb_type[32];
    int capacity;
    int usb_online;
    int charging_enabled;
    int charge_done;
    double temp_c;
    long voltage_uv;
    long current_ua;
    long signed_ma;
    double power_w;
    long charge_counter_uah;
    long charge_full_uah;
    long charge_full_design_uah;
    int cycle_count;
} BatteryInfo;

static void read_battery(BatteryInfo *b, HwCaps *hc, int daemon_paused_charge) {
    memset(b, 0, sizeof(*b));
    snprintf(b->status, sizeof(b->status), "Unknown");
    snprintf(b->charge_type, sizeof(b->charge_type), "N/A");
    snprintf(b->usb_type, sizeof(b->usb_type), "None");
    b->charging_enabled = 1;

    FILE *f = fopen(BATT_UEVENT, "r");
    if (f) {
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = '\0';
            char *k = line;
            char *v = eq + 1;
            size_t len = strlen(v);
            while (len > 0 && (v[len - 1] == '\n' || v[len - 1] == '\r')) v[--len] = '\0';

            if (strcmp(k, "POWER_SUPPLY_STATUS") == 0) snprintf(b->status, sizeof(b->status), "%.31s", v);
            else if (strcmp(k, "POWER_SUPPLY_CHARGE_TYPE") == 0) snprintf(b->charge_type, sizeof(b->charge_type), "%.31s", v);
            else if (strcmp(k, "POWER_SUPPLY_CAPACITY") == 0) b->capacity = atoi(v);
            else if (strcmp(k, "POWER_SUPPLY_TEMP") == 0) b->temp_c = atol(v) / 10.0;
            else if (strcmp(k, "POWER_SUPPLY_VOLTAGE_NOW") == 0) b->voltage_uv = atol(v);
            else if (strcmp(k, "POWER_SUPPLY_CURRENT_NOW") == 0) b->current_ua = atol(v);
            else if (strcmp(k, "POWER_SUPPLY_CHARGE_COUNTER") == 0) {
                long cc = atol(v);
                if (cc > 0 && cc < 30000) cc *= 1000L;
                b->charge_counter_uah = cc;
            }
            else if (strcmp(k, "POWER_SUPPLY_CHARGE_FULL") == 0) {
                long cf = atol(v);
                if (cf > 0 && cf < 30000) cf *= 1000L;
                b->charge_full_uah = cf;
            }
            else if (strcmp(k, "POWER_SUPPLY_CHARGE_FULL_DESIGN") == 0) {
                long cfd = atol(v);
                if (cfd > 0 && cfd < 30000) cfd *= 1000L;
                b->charge_full_design_uah = cfd;
            }
            else if (strcmp(k, "POWER_SUPPLY_CYCLE_COUNT") == 0) b->cycle_count = atoi(v);
            else if (strcmp(k, "POWER_SUPPLY_CHARGING_ENABLED") == 0) b->charging_enabled = atoi(v);
            else if (strcmp(k, "POWER_SUPPLY_CHARGE_DONE") == 0) b->charge_done = atoi(v);
        }
        fclose(f);
    }

    if (hc && hc->chg_sw_path[0]) {
        char sw[32] = {0};
        if (read_file_str(hc->chg_sw_path, sw, sizeof(sw)) == 0 && sw[0]) {
            if (strcmp(sw, hc->chg_sw_en) == 0) b->charging_enabled = 1;
            else if (strcmp(sw, hc->chg_sw_dis) == 0) b->charging_enabled = 0;
        }
    }

    (void)daemon_paused_charge;
    /* Check cached charger supplies first, then fall back to present on any node if offline. */
    char online_dir[192] = {0};
    if (hc && hc->chg_supply_count > 0) {
        for (int i = 0; i < hc->chg_supply_count; i++) {
            char op[256];
            snprintf(op, sizeof(op), "%s/online", hc->chg_supply_dirs[i]);
            if (read_file_long(op, 0) == 1) {
                b->usb_online = 1;
                snprintf(online_dir, sizeof(online_dir), "%s", hc->chg_supply_dirs[i]);
                break;
            }
        }
    } else if (read_file_long("/sys/class/power_supply/usb/online", 0) == 1) {
        b->usb_online = 1;
        snprintf(online_dir, sizeof(online_dir), "/sys/class/power_supply/usb");
    }
    if (!b->usb_online) {
        if (read_file_long("/sys/class/power_supply/usb/present", 0) == 1) {
            b->usb_online = 1;
            snprintf(online_dir, sizeof(online_dir), "/sys/class/power_supply/usb");
        } else if (hc && hc->chg_supply_count > 0) {
            for (int i = 0; i < hc->chg_supply_count; i++) {
                char pp[256];
                snprintf(pp, sizeof(pp), "%s/present", hc->chg_supply_dirs[i]);
                if (read_file_long(pp, 0) == 1) {
                    b->usb_online = 1;
                    snprintf(online_dir, sizeof(online_dir), "%s", hc->chg_supply_dirs[i]);
                    break;
                }
            }
        }
    }
    if (!b->usb_online &&
        (strcmp(b->status, "Charging") == 0 || strcmp(b->status, "Full") == 0)) {
        b->usb_online = 1;
    }

    if (b->usb_online) {
        if (online_dir[0]) {
            char rt[256], tp[256];
            snprintf(rt, sizeof(rt), "%s/real_type", online_dir);
            snprintf(tp, sizeof(tp), "%s/type", online_dir);
            if (read_file_str(rt, b->usb_type, sizeof(b->usb_type)) != 0 || b->usb_type[0] == '\0') {
                read_file_str(tp, b->usb_type, sizeof(b->usb_type));
            }
        }
        if (b->usb_type[0] == '\0') {
            if (read_file_str(USB_TYPE, b->usb_type, sizeof(b->usb_type)) != 0 || b->usb_type[0] == '\0') {
                read_file_str(USB_TYPE_ALT, b->usb_type, sizeof(b->usb_type));
            }
        }
        if (b->usb_type[0] == '\0') snprintf(b->usb_type, sizeof(b->usb_type), "USB");
    }

    /* Auto-calibrate current_div & polarity across SoCs (miatoll pre-calibrated to QCOM uA) */
    if (hc && !hc->is_miatoll && b->current_ua != 0) {
        long abs_cur = labs(b->current_ua);
        double v_est = (b->voltage_uv > 0 && b->voltage_uv < 20000) ? (b->voltage_uv / 1000.0) : (b->voltage_uv / 1000000.0);
        if (v_est < 2.5 || v_est > 6.0) v_est = 4.0;
        double mw_if_ma = v_est * (double)abs_cur;
        if (abs_cur >= 20000) {
            hc->current_div = 1000;
            hc->div_low_streak = 0;
        } else if (hc->current_div == 1000 && b->capacity < 95 &&
                   (strcmp(b->status, "Charging") == 0 || strcmp(b->status, "Discharging") == 0) &&
                   abs_cur >= 200 && abs_cur <= 8000 &&
                   mw_if_ma >= 500.0 && mw_if_ma <= 120000.0) {
            hc->div_low_streak++;
            if (hc->div_low_streak >= 5) hc->current_div = 1;
        } else {
            hc->div_low_streak = 0;
        }
        int obs_inv = -1;
        if (strcmp(b->status, "Charging") == 0) {
            obs_inv = (b->current_ua < 0) ? 1 : 0;
        } else if (strcmp(b->status, "Discharging") == 0 && abs_cur > 50) {
            obs_inv = (b->current_ua > 0) ? 1 : 0;
        }
        if (obs_inv >= 0) {
            if (hc->current_invert < 0) {
                hc->current_invert = obs_inv;
                hc->inv_mismatch_streak = 0;
            } else if (obs_inv != hc->current_invert) {
                hc->inv_mismatch_streak++;
                if (hc->inv_mismatch_streak >= 5) {
                    hc->current_invert = obs_inv;
                    hc->inv_mismatch_streak = 0;
                }
            } else {
                hc->inv_mismatch_streak = 0;
            }
        }
    }

    int inv = (hc && hc->current_invert >= 0) ? hc->current_invert : 1;
    long div = (hc && hc->current_div > 0) ? hc->current_div : 1000;
    b->signed_ma = inv ? (-b->current_ua / div) : (b->current_ua / div);
    double abs_a = (div == 1) ? (labs(b->current_ua) / 1000.0) : (labs(b->current_ua) / 1000000.0);
    double volts = (b->voltage_uv > 0 && b->voltage_uv < 20000) ? (b->voltage_uv / 1000.0) : (b->voltage_uv / 1000000.0);
    b->power_w = volts * abs_a;
}

static int is_screen_on(const HwCaps *hc) {
    static int last_state = 1;
    static time_t last_dumpsys = 0;

    if (hc && hc->backlight_path[0]) {
        long br = read_file_long(hc->backlight_path, -1);
        if (br >= 0) {
            int st = (br > 0);
            pthread_mutex_lock(&g_screen_mu);
            last_state = st;
            pthread_mutex_unlock(&g_screen_mu);
            return st;
        }
    }
    if (hc && hc->drm_dpms_path[0]) {
        char dpms[32];
        if (read_file_str(hc->drm_dpms_path, dpms, sizeof(dpms)) == 0 && dpms[0]) {
            int st = (strcasecmp(dpms, "On") == 0);
            pthread_mutex_lock(&g_screen_mu);
            last_state = st;
            pthread_mutex_unlock(&g_screen_mu);
            return st;
        }
    }
    time_t now = time(NULL);
    int need_query = 0;
    int cached = 1;
    pthread_mutex_lock(&g_screen_mu);
    cached = last_state;
    if (now - last_dumpsys >= 5) {
        last_dumpsys = now;
        need_query = 1;
    }
    pthread_mutex_unlock(&g_screen_mu);

    if (need_query) {
        int qst = cached;
        DynBuf pout;
        db_init(&pout, 4096);
        char *pargv[] = {"dumpsys", "power", NULL};
        if (run_exec_capture_timeout("/system/bin/dumpsys", pargv, &pout, 8) == 0 && pout.data) {
            for (char *ln = pout.data; ln && *ln;) {
                char *nl = strchr(ln, '\n');
                if (nl) *nl = '\0';
                if (strstr(ln, "mWakefulness=") != NULL || strstr(ln, "Display Power:") != NULL) {
                    qst = (strstr(ln, "Awake") != NULL || strstr(ln, "state=ON") != NULL);
                    break;
                }
                ln = nl ? (nl + 1) : NULL;
            }
        }
        db_free(&pout);
        pthread_mutex_lock(&g_screen_mu);
        last_state = qst;
        cached = qst;
        pthread_mutex_unlock(&g_screen_mu);
    }
    return cached;
}

typedef struct {
    time_t start_ts;
    int start_soc;
    double sot_sec;
    double screen_off_sec;
    double deep_sleep_sec;
    long long sot_ma_sum;
    long sot_samples;
    long long off_ma_sum;
    long off_samples;
    double peak_temp_c;
    int was_plugged;
    int peak_plugged_soc;
    int plug_start_soc;
    double sot_uah;
    double sot_meas_sec;
    double off_uah;
    double off_meas_sec;
    double deep_uah;
    double deep_meas_sec;
    double off_since_uah_sec;
    long prev_charge_uah;
    int has_prev_uah;
} CycleState;

static void load_cycle_state(CycleState *cs, const BatteryInfo *b) {
    memset(cs, 0, sizeof(*cs));
    cs->start_ts = time(NULL);
    cs->start_soc = b->capacity;
    cs->peak_temp_c = b->temp_c;
    cs->was_plugged = b->usb_online;
    cs->plug_start_soc = b->capacity;
    cs->peak_plugged_soc = b->capacity;

    FILE *f = fopen(CYCLE_STATE_PATH, "r");
    if (!f) return;
    int loaded_plugged = -1;
    int loaded_plug_start = -1;
    int loaded_peak_plug = -1;
    char k[64], v[64];
    while (fscanf(f, "%63[^=]=%63s\n", k, v) == 2) {
        if (strcmp(k, "start_ts") == 0) cs->start_ts = (time_t)atoll(v);
        else if (strcmp(k, "start_soc") == 0) cs->start_soc = atoi(v);
        else if (strcmp(k, "sot_sec") == 0) cs->sot_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "screen_off_sec") == 0) cs->screen_off_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "deep_sleep_sec") == 0) cs->deep_sleep_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "sot_ma_sum") == 0) cs->sot_ma_sum = atoll(v);
        else if (strcmp(k, "sot_samples") == 0) cs->sot_samples = atol(v);
        else if (strcmp(k, "off_ma_sum") == 0) cs->off_ma_sum = atoll(v);
        else if (strcmp(k, "off_samples") == 0) cs->off_samples = atol(v);
        else if (strcmp(k, "peak_temp_c") == 0) cs->peak_temp_c = parse_finite_double(v, b->temp_c);
        else if (strcmp(k, "sot_uah") == 0) cs->sot_uah = parse_finite_double(v, 0.0);
        else if (strcmp(k, "sot_meas_sec") == 0) cs->sot_meas_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "off_uah") == 0) cs->off_uah = parse_finite_double(v, 0.0);
        else if (strcmp(k, "off_meas_sec") == 0) cs->off_meas_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "deep_uah") == 0) cs->deep_uah = parse_finite_double(v, 0.0);
        else if (strcmp(k, "deep_meas_sec") == 0) cs->deep_meas_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "off_since_uah_sec") == 0) cs->off_since_uah_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "was_plugged") == 0) loaded_plugged = atoi(v) ? 1 : 0;
        else if (strcmp(k, "plug_start_soc") == 0) loaded_plug_start = atoi(v);
        else if (strcmp(k, "peak_plugged_soc") == 0) loaded_peak_plug = atoi(v);
    }
    fclose(f);

    if (loaded_plugged == 1) {
        cs->was_plugged = 1;
        cs->plug_start_soc = (loaded_plug_start >= 0 && loaded_plug_start <= 100) ? loaded_plug_start : b->capacity;
        cs->peak_plugged_soc = (loaded_peak_plug >= 0 && loaded_peak_plug <= 100) ? loaded_peak_plug : b->capacity;
        if (b->usb_online && b->capacity > cs->peak_plugged_soc) cs->peak_plugged_soc = b->capacity;
    }
}

static void save_cycle_state(const CycleState *cs, int force) {
    static char last_written[768] = "";
    char buf[768];
    int n = snprintf(buf, sizeof(buf),
            "start_ts=%lld\nstart_soc=%d\nsot_sec=%.1f\nscreen_off_sec=%.1f\n"
            "deep_sleep_sec=%.1f\nsot_ma_sum=%lld\nsot_samples=%ld\n"
            "off_ma_sum=%lld\noff_samples=%ld\npeak_temp_c=%.1f\n"
            "sot_uah=%.1f\nsot_meas_sec=%.1f\noff_uah=%.1f\noff_meas_sec=%.1f\n"
            "deep_uah=%.1f\ndeep_meas_sec=%.1f\noff_since_uah_sec=%.1f\n"
            "was_plugged=%d\nplug_start_soc=%d\npeak_plugged_soc=%d\n",
            (long long)cs->start_ts, cs->start_soc, cs->sot_sec, cs->screen_off_sec,
            cs->deep_sleep_sec, cs->sot_ma_sum, cs->sot_samples,
            cs->off_ma_sum, cs->off_samples, cs->peak_temp_c,
            cs->sot_uah, cs->sot_meas_sec, cs->off_uah, cs->off_meas_sec,
            cs->deep_uah, cs->deep_meas_sec, cs->off_since_uah_sec,
            cs->was_plugged, cs->plug_start_soc, cs->peak_plugged_soc);
    if (n <= 0 || (size_t)n >= sizeof(buf)) return;
    if (!force && last_written[0] != '\0' && strcmp(buf, last_written) == 0) return;

    char tmp[128];
    snprintf(tmp, sizeof(tmp), "%s.tmp", CYCLE_STATE_PATH);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    size_t wr = fwrite(buf, 1, (size_t)n, f);
    fclose(f);
    if (wr != (size_t)n) {
        unlink(tmp);
        return;
    }
    chmod(tmp, 0644);
    if (rename(tmp, CYCLE_STATE_PATH) == 0) {
        memcpy(last_written, buf, (size_t)n + 1);
    }
}

typedef struct {
    long long end_ts;
    int start_soc;
    int end_soc;
    double sot_sec;
    double screen_off_sec;
    double deep_sleep_sec;
    long avg_sot_ma;
    long avg_off_ma;
    double peak_temp_c;
    long long start_ts;
    double sot_pct_hr;
    double off_pct_hr;
    long used_mah;
} CycleHistEntry;

static int parse_cycle_hist_line(const char *line, CycleHistEntry *e) {
    memset(e, 0, sizeof(*e));
    e->sot_pct_hr = -1.0;
    e->off_pct_hr = -1.0;
    int n = sscanf(line, "%lld,%d,%d,%lf,%lf,%lf,%ld,%ld,%lf,%lld,%lf,%lf,%ld",
                   &e->end_ts, &e->start_soc, &e->end_soc,
                   &e->sot_sec, &e->screen_off_sec, &e->deep_sleep_sec,
                   &e->avg_sot_ma, &e->avg_off_ma, &e->peak_temp_c,
                   &e->start_ts, &e->sot_pct_hr, &e->off_pct_hr, &e->used_mah);
    return n >= 9;
}

typedef struct {
    int active;
    int finalized;
    int reached_full;
    time_t start_ts;
    time_t full_taper_since;
    int start_soc;
    int peak_soc;
    long prev_uah;
    long peak_uah;
    long long accum_uah;
    double integ_mah;
    double integ_sec;
    double gap_sec;
    int was_paused;

    double real_health_mah;
    double real_health_pct;
    int sample_count;
} HealthTracker;

static void archive_cycle_state(const CycleState *cs, const HealthTracker *ht,
                                const BatteryInfo *b, int end_soc) {
    if (cs->sot_sec < 300.0 && (cs->sot_sec + cs->screen_off_sec) < 1800.0) return;

    CycleHistEntry entries[MAX_HIST_ENTRIES];
    int n = 0;
    FILE *rf = fopen(CYCLE_HIST_PATH, "r");
    if (rf) {
        char line[384];
        while (fgets(line, sizeof(line), rf)) {
            if (line[0] == '#' || !isdigit((unsigned char)line[0])) continue;
            CycleHistEntry e;
            if (parse_cycle_hist_line(line, &e)) {
                if (n < MAX_HIST_ENTRIES - 1) {
                    entries[n++] = e;
                } else {
                    memmove(&entries[0], &entries[1], sizeof(CycleHistEntry) * (MAX_HIST_ENTRIES - 2));
                    entries[MAX_HIST_ENTRIES - 2] = e;
                }
            }
        }
        fclose(rf);
    }

    double ref_full_mah = (ht && ht->sample_count > 0 && ht->real_health_mah > 1000.0)
                              ? ht->real_health_mah
                              : ((b && b->charge_full_uah > 0) ? (b->charge_full_uah / 1000.0) : 5020.0);
    long avg_sot_ma = (cs->sot_samples > 0) ? (long)(cs->sot_ma_sum / cs->sot_samples) : 0;
    long avg_off_ma = (cs->off_meas_sec >= 60.0 && cs->off_uah > 0.0)
                          ? (long)((cs->off_uah / 1000.0) / (cs->off_meas_sec / 3600.0) + 0.5)
                          : ((cs->off_samples > 0) ? (long)(cs->off_ma_sum / cs->off_samples) : 0);
    double sot_pct_hr = -1.0;
    if (cs->sot_meas_sec >= 30.0 && cs->sot_uah > 0.0) {
        sot_pct_hr = (cs->sot_uah / 1000.0 / ref_full_mah) * 100.0 / (cs->sot_meas_sec / 3600.0);
    } else if (avg_sot_ma > 0) {
        sot_pct_hr = ((double)avg_sot_ma / ref_full_mah) * 100.0;
    }
    double off_pct_hr = -1.0;
    if (cs->off_meas_sec >= 30.0 && cs->off_uah >= 0.0) {
        off_pct_hr = (cs->off_uah / 1000.0 / ref_full_mah) * 100.0 / (cs->off_meas_sec / 3600.0);
    } else if (avg_off_ma > 0 && cs->screen_off_sec >= 30.0) {
        off_pct_hr = ((double)avg_off_ma / ref_full_mah) * 100.0;
    }
    long used_mah = (long)((cs->sot_uah + cs->off_uah) / 1000.0 + 0.5);

    CycleHistEntry cur;
    cur.end_ts = (long long)time(NULL);
    cur.start_soc = cs->start_soc;
    cur.end_soc = end_soc;
    cur.sot_sec = cs->sot_sec;
    cur.screen_off_sec = cs->screen_off_sec;
    cur.deep_sleep_sec = cs->deep_sleep_sec;
    cur.avg_sot_ma = avg_sot_ma;
    cur.avg_off_ma = avg_off_ma;
    cur.peak_temp_c = cs->peak_temp_c;
    cur.start_ts = (long long)cs->start_ts;
    cur.sot_pct_hr = sot_pct_hr;
    cur.off_pct_hr = off_pct_hr;
    cur.used_mah = used_mah;

    entries[n++] = cur;

    char tmp[128];
    snprintf(tmp, sizeof(tmp), "%s.tmp", CYCLE_HIST_PATH);
    FILE *wf = fopen(tmp, "w");
    if (!wf) return;
    fprintf(wf, "#end_ts,start_soc,end_soc,sot_sec,screen_off_sec,deep_sleep_sec,avg_sot_ma,avg_off_ma,peak_temp_c,start_ts,sot_pct_hr,off_pct_hr,used_mah\n");
    for (int i = 0; i < n; i++) {
        fprintf(wf, "%lld,%d,%d,%.0f,%.0f,%.0f,%ld,%ld,%.1f,%lld,%.2f,%.2f,%ld\n",
                entries[i].end_ts, entries[i].start_soc, entries[i].end_soc,
                entries[i].sot_sec, entries[i].screen_off_sec, entries[i].deep_sleep_sec,
                entries[i].avg_sot_ma, entries[i].avg_off_ma, entries[i].peak_temp_c,
                entries[i].start_ts, entries[i].sot_pct_hr, entries[i].off_pct_hr,
                entries[i].used_mah);
    }
    fclose(wf);
    chmod(tmp, 0644);
    rename(tmp, CYCLE_HIST_PATH);
}

static void emit_cycle_history_json(FILE *f) {
    CycleHistEntry entries[MAX_HIST_ENTRIES];
    int n = 0;
    FILE *rf = fopen(CYCLE_HIST_PATH, "r");
    if (rf) {
        char line[384];
        while (fgets(line, sizeof(line), rf)) {
            if (line[0] == '#' || !isdigit((unsigned char)line[0])) continue;
            CycleHistEntry e;
            if (parse_cycle_hist_line(line, &e)) {
                if (n < MAX_HIST_ENTRIES) {
                    entries[n++] = e;
                } else {
                    memmove(&entries[0], &entries[1], sizeof(CycleHistEntry) * (MAX_HIST_ENTRIES - 1));
                    entries[MAX_HIST_ENTRIES - 1] = e;
                }
            }
        }
        fclose(rf);
    }
    fputc('[', f);
    for (int i = 0; i < n; i++) {
        double ds_pct = (entries[i].screen_off_sec > 5.0)
                            ? (entries[i].deep_sleep_sec * 100.0 / entries[i].screen_off_sec)
                            : 0.0;
        if (ds_pct > 100.0) ds_pct = 100.0;
        if (i > 0) fputc(',', f);
        fprintf(f,
                "{\"ts\":%lld,\"start_ts\":%lld,\"start_soc\":%d,\"end_soc\":%d,"
                "\"sot_sec\":%.0f,\"screen_off_sec\":%.0f,\"deep_sleep_sec\":%.0f,"
                "\"deep_sleep_pct\":%.1f,\"sot_pct_hr\":%.2f,\"off_pct_hr\":%.2f,"
                "\"avg_sot_ma\":%ld,\"avg_off_ma\":%ld,\"used_mah\":%ld,\"peak_temp_c\":%.1f}",
                entries[i].end_ts, entries[i].start_ts, entries[i].start_soc, entries[i].end_soc,
                entries[i].sot_sec, entries[i].screen_off_sec, entries[i].deep_sleep_sec,
                ds_pct, entries[i].sot_pct_hr, entries[i].off_pct_hr,
                entries[i].avg_sot_ma, entries[i].avg_off_ma, entries[i].used_mah,
                entries[i].peak_temp_c);
    }
    fputc(']', f);
}

typedef struct {
    int active;
    time_t start_ts;
    time_t last_ts;
    double normal_chg_sec;
    int start_soc;
    int peak_soc;
    double dur_sec;
    long prev_uah;
    int has_prev_uah;
    long long accum_uah;
    double integ_mah;
    long long ma_sum;
    double w_sum;
    long samples;
    double peak_w;
    double peak_temp_c;
    char usb_type[32];
    int saw_bypass;
    int saw_limit;
    int saw_thermal;
    int reached_full;
} ChargeSessionState;

typedef struct {
    long long start_ts;
    long long end_ts;
    int start_soc;
    int end_soc;
    double dur_sec;
    long mah_gained;
    long avg_ma;
    double avg_w;
    double peak_w;
    double peak_temp_c;
    char usb_type[32];
    char end_tag[24];
} ChargeHistEntry;

static void save_charge_session(const ChargeSessionState *chs, int force, int allow_steady_skip) {
    static char last_written[768] = "";
    static char last_core_sig[512] = "";
    const char *ut = chs->usb_type[0] ? chs->usb_type : "USB";
    char buf[768];
    int n = snprintf(buf, sizeof(buf),
            "active=%d\nstart_ts=%lld\nlast_ts=%lld\nstart_soc=%d\npeak_soc=%d\ndur_sec=%.1f\n"
            "accum_uah=%lld\ninteg_mah=%.2f\nma_sum=%lld\nw_sum=%.2f\nsamples=%ld\n"
            "peak_w=%.2f\npeak_temp_c=%.1f\nusb_type=%s\n"
            "saw_bypass=%d\nsaw_limit=%d\nsaw_thermal=%d\nreached_full=%d\n",
            chs->active, (long long)chs->start_ts, (long long)chs->last_ts,
            chs->start_soc, chs->peak_soc,
            chs->dur_sec, chs->accum_uah, chs->integ_mah, chs->ma_sum, chs->w_sum,
            chs->samples, chs->peak_w, chs->peak_temp_c, ut,
            chs->saw_bypass, chs->saw_limit, chs->saw_thermal, chs->reached_full);
    if (n <= 0 || (size_t)n >= sizeof(buf)) return;

    char core_sig[512];
    int cn = snprintf(core_sig, sizeof(core_sig),
            "%d|%lld|%d|%d|%lld|%.2f|%lld|%.2f|%ld|%.2f|%.1f|%s|%d|%d|%d|%d",
            chs->active, (long long)chs->start_ts, chs->start_soc, chs->peak_soc,
            chs->accum_uah, chs->integ_mah, chs->ma_sum, chs->w_sum,
            chs->samples, chs->peak_w, chs->peak_temp_c, ut,
            chs->saw_bypass, chs->saw_limit, chs->saw_thermal, chs->reached_full);
    if (!force) {
        if (last_written[0] != '\0' && strcmp(buf, last_written) == 0) return;
        if (allow_steady_skip && cn > 0 && (size_t)cn < sizeof(core_sig) &&
            last_core_sig[0] != '\0' && strcmp(core_sig, last_core_sig) == 0) {
            return;
        }
    }

    char tmp[128];
    snprintf(tmp, sizeof(tmp), "%s.tmp", CHARGE_STATE_PATH);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    size_t wr = fwrite(buf, 1, (size_t)n, f);
    fclose(f);
    if (wr != (size_t)n) {
        unlink(tmp);
        return;
    }
    chmod(tmp, 0644);
    if (rename(tmp, CHARGE_STATE_PATH) == 0) {
        memcpy(last_written, buf, (size_t)n + 1);
        if (cn > 0 && (size_t)cn < sizeof(core_sig)) {
            memcpy(last_core_sig, core_sig, (size_t)cn + 1);
        }
    }
}

static void load_charge_session(ChargeSessionState *chs, const BatteryInfo *b) {
    memset(chs, 0, sizeof(*chs));
    FILE *f = fopen(CHARGE_STATE_PATH, "r");
    if (f) {
        char line[160];
        while (fgets(line, sizeof(line), f)) {
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = '\0';
            char *k = line;
            char *v = eq + 1;
            size_t len = strlen(v);
            while (len > 0 && (v[len - 1] == '\n' || v[len - 1] == '\r')) v[--len] = '\0';
            if (strcmp(k, "active") == 0) chs->active = atoi(v) != 0;
            else if (strcmp(k, "start_ts") == 0) chs->start_ts = (time_t)atoll(v);
            else if (strcmp(k, "last_ts") == 0) chs->last_ts = (time_t)atoll(v);
            else if (strcmp(k, "start_soc") == 0) chs->start_soc = atoi(v);
            else if (strcmp(k, "peak_soc") == 0) chs->peak_soc = atoi(v);
            else if (strcmp(k, "dur_sec") == 0) chs->dur_sec = parse_finite_double(v, 0.0);
            else if (strcmp(k, "accum_uah") == 0) chs->accum_uah = atoll(v);
            else if (strcmp(k, "integ_mah") == 0) chs->integ_mah = parse_finite_double(v, 0.0);
            else if (strcmp(k, "ma_sum") == 0) chs->ma_sum = atoll(v);
            else if (strcmp(k, "w_sum") == 0) chs->w_sum = parse_finite_double(v, 0.0);
            else if (strcmp(k, "samples") == 0) chs->samples = atol(v);
            else if (strcmp(k, "peak_w") == 0) chs->peak_w = parse_finite_double(v, 0.0);
            else if (strcmp(k, "peak_temp_c") == 0) chs->peak_temp_c = parse_finite_double(v, 0.0);
            else if (strcmp(k, "usb_type") == 0) snprintf(chs->usb_type, sizeof(chs->usb_type), "%.31s", v);
            else if (strcmp(k, "saw_bypass") == 0) chs->saw_bypass = atoi(v) != 0;
            else if (strcmp(k, "saw_limit") == 0) chs->saw_limit = atoi(v) != 0;
            else if (strcmp(k, "saw_thermal") == 0) chs->saw_thermal = atoi(v) != 0;
            else if (strcmp(k, "reached_full") == 0) chs->reached_full = atoi(v) != 0;
        }
        fclose(f);
    }
    if (chs->active && b && b->usb_online && b->charge_counter_uah > 0) {
        chs->prev_uah = b->charge_counter_uah;
        chs->has_prev_uah = 1;
    }
}

static int archive_charge_session(const ChargeSessionState *chs, int end_soc) {
    long mah_gained = (chs->accum_uah >= 5000)
                          ? (long)(chs->accum_uah / 1000.0 + 0.5)
                          : (long)(chs->integ_mah + 0.5);
    if (mah_gained < 0) mah_gained = 0;
    if (chs->dur_sec < 120.0 && (chs->peak_soc - chs->start_soc) < 1 && mah_gained < 30) {
        return 0;
    }

    ChargeHistEntry entries[MAX_HIST_ENTRIES];
    int n = 0;
    FILE *rf = fopen(CHARGE_HIST_PATH, "r");
    if (rf) {
        char line[384];
        while (fgets(line, sizeof(line), rf)) {
            if (line[0] == '#' || !isdigit((unsigned char)line[0])) continue;
            ChargeHistEntry e;
            memset(&e, 0, sizeof(e));
            if (sscanf(line, "%lld,%lld,%d,%d,%lf,%ld,%ld,%lf,%lf,%lf,%31[^,],%23[^,\r\n]",
                       &e.start_ts, &e.end_ts, &e.start_soc, &e.end_soc,
                       &e.dur_sec, &e.mah_gained, &e.avg_ma, &e.avg_w,
                       &e.peak_w, &e.peak_temp_c, e.usb_type, e.end_tag) == 12) {
                if (n < MAX_HIST_ENTRIES - 1) {
                    entries[n++] = e;
                } else {
                    memmove(&entries[0], &entries[1], sizeof(ChargeHistEntry) * (MAX_HIST_ENTRIES - 2));
                    entries[MAX_HIST_ENTRIES - 2] = e;
                }
            }
        }
        fclose(rf);
    }

    ChargeHistEntry cur;
    memset(&cur, 0, sizeof(cur));
    time_t now_arch = time(NULL);
    cur.start_ts = (long long)chs->start_ts;
    cur.end_ts = (chs->last_ts > chs->start_ts && (now_arch - chs->last_ts) > 300)
                     ? (long long)chs->last_ts
                     : (long long)now_arch;
    cur.start_soc = chs->start_soc;
    cur.end_soc = (end_soc > chs->peak_soc) ? end_soc : chs->peak_soc;
    cur.dur_sec = chs->dur_sec;
    cur.mah_gained = mah_gained;
    cur.avg_ma = (chs->samples > 0) ? (long)(chs->ma_sum / chs->samples) : 0;
    cur.avg_w = (chs->samples > 0) ? (chs->w_sum / (double)chs->samples) : 0.0;
    cur.peak_w = chs->peak_w;
    cur.peak_temp_c = chs->peak_temp_c;
    snprintf(cur.usb_type, sizeof(cur.usb_type), "%.31s",
             chs->usb_type[0] ? chs->usb_type : "USB");
    for (char *p = cur.usb_type; *p; p++) {
        if (*p == ',' || *p == '\n' || *p == '\r') *p = '_';
    }
    const char *etag = "unplugged";
    if (chs->reached_full || cur.end_soc >= 100) etag = "full";
    else if (chs->saw_limit) etag = "limit";
    else if (chs->saw_bypass) etag = "bypass";
    else if (chs->saw_thermal) etag = "thermal";
    snprintf(cur.end_tag, sizeof(cur.end_tag), "%s", etag);

    entries[n++] = cur;

    char tmp[128];
    snprintf(tmp, sizeof(tmp), "%s.tmp", CHARGE_HIST_PATH);
    FILE *wf = fopen(tmp, "w");
    if (!wf) return 0;
    fprintf(wf, "#start_ts,end_ts,start_soc,end_soc,dur_sec,mah_gained,avg_ma,avg_w,peak_w,peak_temp_c,usb_type,end_tag\n");
    for (int i = 0; i < n; i++) {
        fprintf(wf, "%lld,%lld,%d,%d,%.0f,%ld,%ld,%.2f,%.2f,%.1f,%s,%s\n",
                entries[i].start_ts, entries[i].end_ts,
                entries[i].start_soc, entries[i].end_soc,
                entries[i].dur_sec, entries[i].mah_gained,
                entries[i].avg_ma, entries[i].avg_w,
                entries[i].peak_w, entries[i].peak_temp_c,
                entries[i].usb_type, entries[i].end_tag);
    }
    fclose(wf);
    chmod(tmp, 0644);
    rename(tmp, CHARGE_HIST_PATH);
    return 1;
}

static int update_charge_session(ChargeSessionState *chs, const BatteryInfo *b,
                                 const char *charge_state, double wall_dt) {
    if (!b->usb_online) {
        if (!chs->active) return 0;
        int recorded = archive_charge_session(chs, b->capacity);
        memset(chs, 0, sizeof(*chs));
        save_charge_session(chs, 1, 0);
        return recorded;
    }

    if (!chs->active) {
        memset(chs, 0, sizeof(*chs));
        chs->active = 1;
        chs->start_ts = time(NULL);
        chs->last_ts = chs->start_ts;
        chs->normal_chg_sec = 0.0;
        chs->start_soc = b->capacity;
        chs->peak_soc = b->capacity;
        chs->peak_temp_c = b->temp_c;
        snprintf(chs->usb_type, sizeof(chs->usb_type), "%.31s",
                 (b->usb_type[0] && strcmp(b->usb_type, "None") != 0) ? b->usb_type : "USB");
        if (b->charge_counter_uah > 0) {
            chs->prev_uah = b->charge_counter_uah;
            chs->has_prev_uah = 1;
        }
        save_charge_session(chs, 1, 0);
        return 0;
    }

    chs->last_ts = time(NULL);
    if (wall_dt > 0.0 && wall_dt < 86400.0) chs->dur_sec += wall_dt;
    if (b->capacity > chs->peak_soc) chs->peak_soc = b->capacity;
    if (b->temp_c > chs->peak_temp_c) chs->peak_temp_c = b->temp_c;
    if (b->usb_type[0] && strcmp(b->usb_type, "None") != 0 &&
        (chs->usb_type[0] == '\0' || strcmp(chs->usb_type, "USB") == 0)) {
        snprintf(chs->usb_type, sizeof(chs->usb_type), "%.31s", b->usb_type);
    }
    if (strcmp(charge_state, "bypass") == 0) {
        chs->saw_bypass = 1;
        chs->normal_chg_sec = 0.0;
    } else if (strcmp(charge_state, "limit_reached") == 0) {
        chs->saw_limit = 1;
        chs->normal_chg_sec = 0.0;
    } else if (strcmp(charge_state, "thermal_cooldown") == 0) {
        chs->saw_thermal = 1;
        chs->normal_chg_sec = 0.0;
    } else if (strcmp(charge_state, "charging") == 0) {
        if (wall_dt > 0.0 && wall_dt < 86400.0) chs->normal_chg_sec += wall_dt;
        if (chs->normal_chg_sec >= 60.0) {
            chs->saw_limit = 0;
            chs->saw_thermal = 0;
            chs->saw_bypass = 0;
        }
    }
    if (b->charge_done || b->capacity >= 100) chs->reached_full = 1;

    if (b->charge_counter_uah > 0) {
        if (!chs->has_prev_uah) {
            chs->prev_uah = b->charge_counter_uah;
            chs->has_prev_uah = 1;
        } else {
            long delta = b->charge_counter_uah - chs->prev_uah;
            if (delta > 0 && delta < 500000) chs->accum_uah += delta;
            chs->prev_uah = b->charge_counter_uah;
        }
    }

    if (strcmp(charge_state, "bypass") != 0 && b->signed_ma > 30) {
        if (wall_dt > 0.0 && wall_dt <= 15.0) {
            chs->integ_mah += ((double)b->signed_ma * wall_dt) / 3600.0;
        }
        chs->ma_sum += b->signed_ma;
        chs->w_sum += b->power_w;
        chs->samples++;
        if (b->power_w > chs->peak_w) chs->peak_w = b->power_w;
    }
    return 0;
}

static void emit_charge_history_json(FILE *f) {
    ChargeHistEntry entries[MAX_HIST_ENTRIES];
    int n = 0;
    FILE *rf = fopen(CHARGE_HIST_PATH, "r");
    if (rf) {
        char line[384];
        while (fgets(line, sizeof(line), rf)) {
            if (line[0] == '#' || !isdigit((unsigned char)line[0])) continue;
            ChargeHistEntry e;
            memset(&e, 0, sizeof(e));
            if (sscanf(line, "%lld,%lld,%d,%d,%lf,%ld,%ld,%lf,%lf,%lf,%31[^,],%23[^,\r\n]",
                       &e.start_ts, &e.end_ts, &e.start_soc, &e.end_soc,
                       &e.dur_sec, &e.mah_gained, &e.avg_ma, &e.avg_w,
                       &e.peak_w, &e.peak_temp_c, e.usb_type, e.end_tag) == 12) {
                if (n < MAX_HIST_ENTRIES) {
                    entries[n++] = e;
                } else {
                    memmove(&entries[0], &entries[1], sizeof(ChargeHistEntry) * (MAX_HIST_ENTRIES - 1));
                    entries[MAX_HIST_ENTRIES - 1] = e;
                }
            }
        }
        fclose(rf);
    }
    fputc('[', f);
    for (int i = 0; i < n; i++) {
        char esc_ut[64], esc_et[48];
        json_escape(entries[i].usb_type, esc_ut, sizeof(esc_ut));
        json_escape(entries[i].end_tag, esc_et, sizeof(esc_et));
        if (i > 0) fputc(',', f);
        fprintf(f,
                "{\"start_ts\":%lld,\"end_ts\":%lld,\"start_soc\":%d,\"end_soc\":%d,"
                "\"dur_sec\":%.0f,\"mah_gained\":%ld,\"avg_ma\":%ld,"
                "\"avg_w\":%.2f,\"peak_w\":%.2f,\"peak_temp_c\":%.1f,"
                "\"usb_type\":\"%s\",\"end_tag\":\"%s\"}",
                entries[i].start_ts, entries[i].end_ts,
                entries[i].start_soc, entries[i].end_soc,
                entries[i].dur_sec, entries[i].mah_gained,
                entries[i].avg_ma, entries[i].avg_w,
                entries[i].peak_w, entries[i].peak_temp_c,
                esc_ut, esc_et);
    }
    fputc(']', f);
}

static char g_last_health_state_buf[512] = "";

static void clear_health_state_file(void) {
    unlink(HEALTH_STATE_PATH);
    g_last_health_state_buf[0] = '\0';
}

static void save_health_state(const HealthTracker *ht, int force) {
    char buf[512];
    int n = snprintf(buf, sizeof(buf),
            "active=%d\nfinalized=%d\nreached_full=%d\n"
            "start_ts=%lld\nstart_soc=%d\npeak_soc=%d\n"
            "prev_uah=%ld\npeak_uah=%ld\naccum_uah=%lld\n"
            "integ_mah=%.3f\ninteg_sec=%.2f\ngap_sec=%.2f\nwas_paused=%d\n",
            ht->active, ht->finalized, ht->reached_full,
            (long long)ht->start_ts, ht->start_soc, ht->peak_soc,
            ht->prev_uah, ht->peak_uah, ht->accum_uah,
            ht->integ_mah, ht->integ_sec, ht->gap_sec, ht->was_paused);
    if (n <= 0 || (size_t)n >= sizeof(buf)) return;
    if (!force && g_last_health_state_buf[0] != '\0' &&
        strcmp(buf, g_last_health_state_buf) == 0) {
        return;
    }

    char tmp[128];
    snprintf(tmp, sizeof(tmp), "%s.tmp", HEALTH_STATE_PATH);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    size_t wr = fwrite(buf, 1, (size_t)n, f);
    fclose(f);
    if (wr != (size_t)n) {
        unlink(tmp);
        return;
    }
    chmod(tmp, 0644);
    if (rename(tmp, HEALTH_STATE_PATH) == 0) {
        memcpy(g_last_health_state_buf, buf, (size_t)n + 1);
    }
}

static void load_health_state(HealthTracker *ht, const BatteryInfo *b) {
    FILE *f = fopen(HEALTH_STATE_PATH, "r");
    if (!f) return;

    int active = 0, finalized = 0, reached_full = 0, was_paused = 0;
    long long start_ts = 0, accum_uah = 0;
    int start_soc = 0, peak_soc = 0;
    long prev_uah = 0, peak_uah = 0;
    double integ_mah = 0.0, integ_sec = 0.0, gap_sec = 0.0;

    char line[128];
    while (fgets(line, sizeof(line), f)) {
        char *eq = strchr(line, '=');
        if (!eq) continue;
        *eq = '\0';
        const char *k = line;
        const char *v = eq + 1;
        if (strcmp(k, "active") == 0) active = atoi(v);
        else if (strcmp(k, "finalized") == 0) finalized = atoi(v);
        else if (strcmp(k, "reached_full") == 0) reached_full = atoi(v);
        else if (strcmp(k, "start_ts") == 0) start_ts = atoll(v);
        else if (strcmp(k, "start_soc") == 0) start_soc = atoi(v);
        else if (strcmp(k, "peak_soc") == 0) peak_soc = atoi(v);
        else if (strcmp(k, "prev_uah") == 0) prev_uah = atol(v);
        else if (strcmp(k, "peak_uah") == 0) peak_uah = atol(v);
        else if (strcmp(k, "accum_uah") == 0) accum_uah = atoll(v);
        else if (strcmp(k, "integ_mah") == 0) integ_mah = parse_finite_double(v, 0.0);
        else if (strcmp(k, "integ_sec") == 0) integ_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "gap_sec") == 0) gap_sec = parse_finite_double(v, 0.0);
        else if (strcmp(k, "was_paused") == 0) was_paused = atoi(v);
    }
    fclose(f);

    time_t now = time(NULL);
    if (!active || start_ts <= 0 || (long long)now - start_ts > 86400) {
        clear_health_state_file();
        return;
    }

    ht->active = active;
    ht->finalized = finalized;
    ht->reached_full = reached_full;
    ht->start_ts = (time_t)start_ts;
    ht->full_taper_since = 0;
    ht->start_soc = start_soc;
    ht->peak_soc = peak_soc;
    ht->prev_uah = prev_uah;
    ht->peak_uah = (peak_uah > 0) ? peak_uah : ((prev_uah > 0) ? prev_uah : b->charge_counter_uah);
    ht->accum_uah = accum_uah;
    ht->integ_mah = integ_mah;
    ht->integ_sec = integ_sec;
    ht->gap_sec = gap_sec;
    ht->was_paused = was_paused;

    if (b->usb_online) {
        int above_peak = (b->capacity > ht->peak_soc) ||
                         (b->capacity == ht->peak_soc &&
                          (ht->peak_uah <= 0 || b->charge_counter_uah > ht->peak_uah));
        if (above_peak && ht->prev_uah > 0 && b->charge_counter_uah > 0) {
            long delta = b->charge_counter_uah - ht->prev_uah;
            if (delta > 0 && delta < 1500000) {
                ht->accum_uah += delta;
                ht->integ_mah += (double)delta / 1000.0;
            }
        }
        if (b->charge_counter_uah > 0) {
            ht->prev_uah = b->charge_counter_uah;
            if (b->charge_counter_uah > ht->peak_uah) ht->peak_uah = b->charge_counter_uah;
        }
        if (b->capacity > ht->peak_soc) ht->peak_soc = b->capacity;
        if (b->charge_done == 1) ht->reached_full = 1;
    }
}

static void recompute_health_summary(HealthTracker *ht, long design_mah) {
    if (design_mah <= 0) design_mah = 5020;
    FILE *f = fopen(HEALTH_CSV_PATH, "r");
    if (!f) {
        ht->real_health_mah = 0.0;
        ht->real_health_pct = 0.0;
        ht->sample_count = 0;
        return;
    }

    typedef struct {
        double weight;
        double est_mah;
    } Entry;
    Entry entries[64];
    int n = 0;
    char line[256];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || !isdigit((unsigned char)line[0])) continue;
        long long ts = 0;
        int s_soc = 0, p_soc = 0;
        double d_mah = 0, est = 0;
        if (sscanf(line, "%lld,%d,%d,%lf,%lf", &ts, &s_soc, &p_soc, &d_mah, &est) == 5) {
            int dsoc = p_soc - s_soc;
            if (dsoc >= HEALTH_MIN_DSOC && est >= design_mah * 0.45 && est <= design_mah * 1.15) {
                if (n < 64) {
                    entries[n].weight = (double)dsoc;
                    entries[n].est_mah = est;
                    n++;
                } else {
                    memmove(&entries[0], &entries[1], sizeof(Entry) * 63);
                    entries[63].weight = (double)dsoc;
                    entries[63].est_mah = est;
                }
            }
        }
    }
    fclose(f);

    ht->sample_count = n;
    if (n == 0) {
        ht->real_health_mah = 0.0;
        ht->real_health_pct = 0.0;
        return;
    }

    int start = (n > 10) ? (n - 10) : 0;
    double wsum = 0.0, vsum = 0.0;
    for (int i = start; i < n; i++) {
        wsum += entries[i].weight;
        vsum += entries[i].weight * entries[i].est_mah;
    }
    ht->real_health_mah = (wsum > 0) ? (vsum / wsum) : 0.0;
    ht->real_health_pct = (design_mah > 0) ? (ht->real_health_mah * 100.0 / design_mah) : 0.0;
}

static int record_health_session(HealthTracker *ht, long design_uah) {
    int recorded = 0;
    long design_mah = (design_uah > 0) ? (design_uah / 1000) : 5020;
    int delta_soc = ht->peak_soc - ht->start_soc;
    double delta_mah = (ht->integ_mah > 100.0 && ht->integ_sec >= 60.0)
                           ? ht->integ_mah
                           : ((ht->accum_uah > 0) ? (ht->accum_uah / 1000.0) : 0.0);
    if (delta_soc >= HEALTH_MIN_DSOC && delta_mah > 0.0) {
        double est_mah = delta_mah / (delta_soc / 100.0);
        if (est_mah >= design_mah * 0.45 && est_mah <= design_mah * 1.15) {
            int need_hdr = (access(HEALTH_CSV_PATH, F_OK) != 0);
            FILE *f = fopen(HEALTH_CSV_PATH, "a");
            if (f) {
                if (need_hdr) fprintf(f, "#ts,start_soc,peak_soc,delta_mah,est_full_mah\n");
                fprintf(f, "%lld,%d,%d,%.1f,%.1f\n",
                        (long long)time(NULL), ht->start_soc, ht->peak_soc, delta_mah, est_mah);
                fclose(f);
                recorded = 1;
            }
            if (recorded) recompute_health_summary(ht, design_mah);
        }
    }
    ht->active = 0;
    ht->finalized = 1;
    ht->reached_full = 0;
    ht->was_paused = 0;
    clear_health_state_file();
    return recorded;
}

static int update_health_tracker(HealthTracker *ht, const BatteryInfo *b, int paused_by_ctrl, double wall_dt) {
    if (!b->usb_online) {
        int rec = 0;
        if (ht->active && !ht->finalized) {
            rec = record_health_session(ht, b->charge_full_design_uah);
        }
        ht->active = 0;
        ht->finalized = 0;
        ht->reached_full = 0;
        ht->was_paused = 0;
        ht->full_taper_since = 0;
        ht->peak_uah = 0;
        clear_health_state_file();
        return rec;
    }

    time_t now_ht = time(NULL);
    int full_done_now = 0;
    if (b->charge_done == 1) {
        full_done_now = 1;
    } else if (b->capacity >= 100 && b->signed_ma <= 40 && b->signed_ma >= -50) {
        if (ht->full_taper_since == 0) ht->full_taper_since = now_ht;
        if (now_ht - ht->full_taper_since >= 30) full_done_now = 1;
    } else {
        ht->full_taper_since = 0;
    }

    if (paused_by_ctrl) {
        if (ht->active && !ht->was_paused && !ht->reached_full) {
            int above_peak = (b->capacity > ht->peak_soc) ||
                             (b->capacity == ht->peak_soc &&
                              (ht->peak_uah <= 0 || b->charge_counter_uah >= ht->peak_uah));
            if (b->capacity > ht->peak_soc) ht->peak_soc = b->capacity;
            if (b->charge_counter_uah > ht->peak_uah) ht->peak_uah = b->charge_counter_uah;
            if (above_peak) {
                long delta = (ht->prev_uah > 0 && b->charge_counter_uah > 0)
                                 ? (b->charge_counter_uah - ht->prev_uah) : 0;
                if (delta > 0 && delta < 500000) ht->accum_uah += delta;
                if (wall_dt > 0.0 && wall_dt <= 15.0 && b->signed_ma > 30 && b->signed_ma < 10000) {
                    ht->integ_mah += ((double)b->signed_ma * wall_dt) / 3600.0;
                    ht->integ_sec += wall_dt;
                }
            }
            if (b->charge_counter_uah > 0) ht->prev_uah = b->charge_counter_uah;
            if (full_done_now) ht->reached_full = 1;
            ht->was_paused = 1;
            save_health_state(ht, 1);
        } else if (ht->active) {
            ht->was_paused = 1;
        }
        return 0;
    }

    if (!ht->active && !ht->finalized && !b->charge_done) {
        if (b->capacity >= 100) return 0;
        ht->active = 1;
        ht->reached_full = 0;
        ht->start_ts = now_ht;
        ht->full_taper_since = 0;
        ht->start_soc = b->capacity;
        ht->peak_soc = b->capacity;
        ht->prev_uah = b->charge_counter_uah;
        ht->peak_uah = b->charge_counter_uah;
        ht->accum_uah = 0;
        ht->integ_mah = 0.0;
        ht->integ_sec = 0.0;
        ht->gap_sec = 0.0;
        ht->was_paused = 0;
        save_health_state(ht, 1);
        return 0;
    }

    if (!ht->active) return 0;

    if (ht->was_paused) {
        if (b->charge_counter_uah > 0) ht->prev_uah = b->charge_counter_uah;
        ht->was_paused = 0;
    }

    if (b->capacity < ht->start_soc && ht->integ_mah < 50.0 && ht->accum_uah < 60000) {
        ht->start_soc = b->capacity;
        ht->peak_soc = b->capacity;
        ht->prev_uah = b->charge_counter_uah;
        ht->peak_uah = b->charge_counter_uah;
        ht->full_taper_since = 0;
        ht->accum_uah = 0;
        ht->integ_mah = 0.0;
        ht->integ_sec = 0.0;
        ht->gap_sec = 0.0;
        return 0;
    }

    if (!ht->reached_full) {
        int above_peak = (b->capacity > ht->peak_soc) ||
                         (b->capacity == ht->peak_soc &&
                          (ht->peak_uah <= 0 || b->charge_counter_uah >= ht->peak_uah));
        if (b->capacity > ht->peak_soc) ht->peak_soc = b->capacity;
        if (b->charge_counter_uah > ht->peak_uah) ht->peak_uah = b->charge_counter_uah;
        long delta = (ht->prev_uah > 0 && b->charge_counter_uah > 0)
                         ? (b->charge_counter_uah - ht->prev_uah) : 0;
        if (above_peak) {
            if (delta > 0 && delta < 500000) {
                ht->accum_uah += delta;
            }
            if (wall_dt > 0.0 && wall_dt <= 15.0) {
                if (b->signed_ma > -5000 && b->signed_ma < 10000) {
                    ht->integ_mah += ((double)b->signed_ma * wall_dt) / 3600.0;
                    if (ht->integ_mah < 0.0) ht->integ_mah = 0.0;
                    if (b->signed_ma > 30) ht->integ_sec += wall_dt;
                }
            } else if (wall_dt > 15.0 && wall_dt < 86400.0) {
                ht->gap_sec += wall_dt;
                if (delta > 0 && delta < 500000) {
                    ht->integ_mah += (double)delta / 1000.0;
                }
            }
        } else if (wall_dt > 15.0 && wall_dt < 86400.0) {
            ht->gap_sec += wall_dt;
        }
        if (full_done_now) ht->reached_full = 1;
    }
    if (b->charge_counter_uah > 0) ht->prev_uah = b->charge_counter_uah;

    if (ht->reached_full && !ht->finalized) {
        return record_health_session(ht, b->charge_full_design_uah);
    }
    return 0;
}

typedef struct {
    int active;
    int thermal_stage; /* 0=Full, 1=Warm (drop GPU/DDR), 2=Hot (full relax, keep bg iso) */
    char pkg[MAX_PKG_LEN];
    char profile[24];
    int game_uid;
    int net_boost_active;
    int thermal_unlocked;
    int thermal_unlock_tripped;
    char paused_thermal_svc[48];
    int miss_ticks;
    int screen_off_ticks;
    time_t screen_off_since;
    int active_ticks;

    char snap_uclamp_top_min[24], snap_uclamp_top_lat[16];
    char snap_uclamp_bg_max[24], snap_uclamp_sysbg_max[24], snap_cpuset_bg[32];
    long snap_upmig, snap_dnmig;
    char snap_sched_lib[256], snap_sched_mask[16];
    char snap_gpu_gov[64], snap_gpu_min[32], snap_gpu_max[32];
    char snap_gpu_fbus[16], snap_gpu_fclk[16], snap_gpu_bus_split[16], snap_gpu_throt[16];
    char snap_ddr0_min[32], snap_ddr6_min[32];
    char snap_l3_0_min[32], snap_l3_6_min[32];
    int changed_dnd;
    int changed_bright_mode;
} GameSession;

static int find_in_gamelist(const GameList *gl, const char *pkg) {
    for (int i = 0; i < gl->count; i++) {
        if (strcmp(gl->pkgs[i], pkg) == 0) return i;
    }
    return -1;
}

typedef struct {
    int game_found;
    char game_pkg[MAX_PKG_LEN];
    char game_prof[24];
    int game_uid;
    int webui_fg;
} TopAppState;

static void scan_top_app_state(const GameList *gl, const HwCaps *hc,
                               int check_game, TopAppState *out) {
    memset(out, 0, sizeof(*out));
    out->game_uid = -1;

    if (g_last_api_ts > 0) {
        time_t api_age = time(NULL) - g_last_api_ts;
        if (api_age >= 0 && api_age < 6) out->webui_fg = 1;
    }
    if (!out->webui_fg) {
        struct stat st;
        if (stat(WEBUI_OPEN_PATH, &st) == 0) {
            time_t age = time(NULL) - st.st_mtime;
            if (age >= 0 && age < 6) out->webui_fg = 1;
        }
    }

    int need_game = (check_game && gl && gl->count > 0);
    int need_webui = (!out->webui_fg);
    if (!need_game && !need_webui) return;
    if (!hc || !hc->top_app_procs[0]) return;

    char mgr_pkg[128] = "";
    if (need_webui) {
        read_root_mgr_pkg(mgr_pkg, sizeof(mgr_pkg));
    }

    FILE *f = fopen(hc->top_app_procs, "r");
    if (!f) return;

    char pid_str[32];
    while (fgets(pid_str, sizeof(pid_str), f)) {
        if (!need_game && !need_webui) break;
        long pid = atol(pid_str);
        if (pid <= 1) continue;

        char path[64], adj[16];
        snprintf(path, sizeof(path), "/proc/%ld/oom_score_adj", pid);
        if (read_file_str(path, adj, sizeof(adj)) != 0) continue;
        if (atoi(adj) != 0) continue;

        snprintf(path, sizeof(path), "/proc/%ld/cmdline", pid);
        char cmd[MAX_PKG_LEN];
        int fd = open(path, O_RDONLY);
        if (fd < 0) continue;
        ssize_t n = read(fd, cmd, sizeof(cmd) - 1);
        close(fd);
        if (n <= 0) continue;
        cmd[n] = '\0';

        if (need_webui) {
            if (strstr(cmd, COMPANION_PKG) ||
                (mgr_pkg[0] && strstr(cmd, mgr_pkg)) ||
                strcasestr(cmd, "bakasu") || strcasestr(cmd, "kernelsu") ||
                strcasestr(cmd, "ksunext") || strcasestr(cmd, "sukisu") ||
                strcasestr(cmd, "apatch") || strcasestr(cmd, "magisk") ||
                strcasestr(cmd, "mmrl") || strcasestr(cmd, "webui")) {
                out->webui_fg = 1;
                need_webui = 0;
            }
        }

        if (need_game) {
            char *colon = strchr(cmd, ':');
            if (colon) *colon = '\0';
            int idx = find_in_gamelist(gl, cmd);
            if (idx >= 0) {
                out->game_found = 1;
                snprintf(out->game_pkg, sizeof(out->game_pkg), "%s", cmd);
                snprintf(out->game_prof, sizeof(out->game_prof), "%s", gl->profiles[idx]);
                char pdir[64];
                struct stat pst;
                snprintf(pdir, sizeof(pdir), "/proc/%ld", pid);
                if (stat(pdir, &pst) == 0) out->game_uid = (int)pst.st_uid;
                need_game = 0;
            }
        }
    }
    fclose(f);
}

static int run_quiet_cmd_tmo(const char *cmd, int timeout_sec) {
    char *argv[] = {"sh", "-c", (char *)cmd, NULL};
    return run_exec_capture_timeout("/system/bin/sh", argv, NULL, timeout_sec);
}

static int run_quiet_cmd(const char *cmd) {
    return run_quiet_cmd_tmo(cmd, 25);
}

static int read_int_exec(const char *path, char *const argv[], int defval, int timeout_sec) {
    DynBuf out;
    db_init(&out, 64);
    int rc = run_exec_capture_timeout(path, argv, &out, timeout_sec);
    int res = defval;
    if (rc == 0 && out.data) {
        char *s = out.data;
        while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
        if (*s != '\0' && (isdigit((unsigned char)*s) || (*s == '-' && isdigit((unsigned char)s[1])))) {
            res = atoi(s);
        }
    }
    db_free(&out);
    return res;
}

static int read_zen_mode(void) {
    char *argv[] = {"settings", "get", "global", "zen_mode", NULL};
    return read_int_exec("/system/bin/settings", argv, -1, 8);
}

static int read_brightness_mode(void) {
    char *argv[] = {"settings", "get", "system", "screen_brightness_mode", NULL};
    return read_int_exec("/system/bin/settings", argv, 0, 8);
}

/* Kernel requires sched_upmigrate >= sched_downmigrate on every sysctl write. */
static void write_sched_migrate_pair(const HwCaps *hc, long up, long dn) {
    if (!hc || !hc->has_sched_migrate) return;
    long cur_dn = read_file_long(SCHED_DNMIG, 85);
    if (up < cur_dn) {
        write_file_long(SCHED_DNMIG, dn);
        write_file_long(SCHED_UPMIG, up);
    } else {
        write_file_long(SCHED_UPMIG, up);
        write_file_long(SCHED_DNMIG, dn);
    }
}

static void write_uclamp_val(const char *path, const char *val) {
    if (!path || !path[0] || !val || !val[0]) return;
    size_t len = strlen(val);
    if (len > 3 && strcmp(val + len - 3, ".00") == 0) {
        char tmp[24];
        size_t copy_len = (len - 3 < sizeof(tmp) - 1) ? (len - 3) : (sizeof(tmp) - 1);
        memcpy(tmp, val, copy_len);
        tmp[copy_len] = '\0';
        write_file_str(path, tmp);
        return;
    }
    write_file_str(path, val);
}

static void write_sched_lib_val(const HwCaps *hc, const char *val) {
    if (!hc || !hc->has_sched_lib) return;
    if (!val || !val[0]) {
        write_file_str(SCHED_LIB_NAME, "\n");
    } else {
        write_file_str(SCHED_LIB_NAME, val);
    }
}

typedef struct {
    const char *name;
    const char *uclamp_min;
    const char *bg_max;
    const char *sysbg_max;
    long upmig;
    long dnmig;
    const char *gpu_min;
    double gpu_min_ratio;
    const char *ddr_min;
    const char *l3_min;
} GameTierSpec;

static const GameTierSpec *get_game_tier_spec(const char *prof) {
    static const GameTierSpec tiers[] = {
        {"lite",          "15", "45", "60", 85, 70, "355000000", 0.45, "2086", "652800000"},
        {"balanced_plus", "25", "35", "45", 75, 60, "430000000", 0.55, "2929", "806400000"},
        {"competitive",   "40", "25", "35", 65, 50, "565000000", 0.72, "3879", "940800000"},
    };
    if (prof) {
        for (int i = 0; i < 3; i++) {
            if (strcmp(prof, tiers[i].name) == 0) return &tiers[i];
        }
    }
    return &tiers[1];
}

/* Preserve kernel scheduler migration aggressiveness (e.g. Flow-X 55/45) instead of regressing upward. */
static void compute_game_migrate_pair(const GameSession *gs, long target_up, long target_dn,
                                      long *out_up, long *out_dn) {
    long snap_up = (gs && gs->snap_upmig > 0) ? gs->snap_upmig : 0;
    long snap_dn = (gs && gs->snap_dnmig > 0) ? gs->snap_dnmig : 0;
    long up = (snap_up > 0 && snap_up < target_up) ? snap_up : target_up;
    long dn = (snap_dn > 0 && snap_dn < target_dn) ? snap_dn : target_dn;
    if (up < 10) up = 10;
    if (dn < 5) dn = 5;
    if (dn > up) dn = (up > 5) ? (up - 5) : up;
    *out_up = up;
    *out_dn = dn;
}

static void resolve_game_profile(const FlowConfig *cfg, const char *per_game_prof,
                                 char *out, size_t out_sz) {
    const char *src = (per_game_prof && per_game_prof[0]) ? per_game_prof : cfg->game_mode_level;
    normalize_game_profile(src, out, out_sz, "balanced_plus");
}

static void apply_game_ddr_l3(const char *prof, const HwCaps *hc) {
    if (!hc || !hc->is_miatoll || !hc->has_ddr_l3) return;
    const GameTierSpec *sp = get_game_tier_spec(prof);
    write_file_str(DDR_LAT0_MIN, sp->ddr_min);
    write_file_str(DDR_LAT6_MIN, sp->ddr_min);
    write_file_str(L3_LAT0_MIN, sp->l3_min);
    write_file_str(L3_LAT6_MIN, sp->l3_min);
}

static void apply_game_boost_stage0(const char *prof, const GameSession *gs, const HwCaps *hc) {
    const GameTierSpec *sp = get_game_tier_spec(prof);

    if (hc->uclamp_top_min[0]) write_file_str(hc->uclamp_top_min, sp->uclamp_min);
    if (hc->uclamp_top_lat[0]) write_file_str(hc->uclamp_top_lat, "1");
    if (hc->uclamp_bg_max[0]) write_file_str(hc->uclamp_bg_max, sp->bg_max);
    if (hc->uclamp_sysbg_max[0]) write_file_str(hc->uclamp_sysbg_max, sp->sysbg_max);
    if (hc->cpuset_bg_cpus[0] && hc->bg_cpuset_game[0]) {
        write_file_str(hc->cpuset_bg_cpus, hc->bg_cpuset_game);
    }
    long eff_up = sp->upmig, eff_dn = sp->dnmig;
    compute_game_migrate_pair(gs, sp->upmig, sp->dnmig, &eff_up, &eff_dn);
    write_sched_migrate_pair(hc, eff_up, eff_dn);

    if (hc->gpu_available) {
        if (hc->gpu_gov_path[0] && strstr(hc->gpu_avail_govs, "msm-adreno-tz") != NULL) {
            /* Keep msm-adreno-tz so kgsl-busmon DDR scaling remains operational. */
            write_file_str(hc->gpu_gov_path, "msm-adreno-tz");
        }
        if (hc->gpu_max_path[0]) {
            if (gs && gs->snap_gpu_max[0]) {
                write_file_str(hc->gpu_max_path, gs->snap_gpu_max);
            } else if (hc->stock_gpu_max > 0) {
                write_file_long(hc->gpu_max_path, hc->stock_gpu_max);
            }
        }
        if (hc->gpu_min_path[0]) {
            if (hc->is_miatoll) {
                write_file_str(hc->gpu_min_path, sp->gpu_min);
            } else if (hc->gpu_opp_count > 0) {
                long gmin = pick_opp_by_ratio(hc->gpu_opps, hc->gpu_opp_count,
                                              sp->gpu_min_ratio, 0);
                if (gmin > 0) write_file_long(hc->gpu_min_path, gmin);
            }
        }
    }
    if (hc->has_kgsl_knobs) {
        write_file_str(GPU_BUS_SPLIT, "0");
        write_file_str(GPU_FBUS, "1");
    }
    if (hc->is_miatoll && hc->has_ddr_l3) {
        apply_game_ddr_l3(prof, hc);
    }

    if (hc->has_sched_lib) {
        char mask_buf[16];
        snprintf(mask_buf, sizeof(mask_buf), "%u", hc->big_cpu_mask ? hc->big_cpu_mask : 192U);
        write_sched_lib_val(hc, GAME_SCHED_LIBS);
        write_file_str(SCHED_LIB_MASK, mask_buf);
    }
}

static void restore_game_gpu_ddr(const GameSession *gs, const HwCaps *hc) {
    if (hc->gpu_available) {
        if (hc->gpu_gov_path[0] && gs->snap_gpu_gov[0]) write_file_str(hc->gpu_gov_path, gs->snap_gpu_gov);
        if (hc->gpu_max_path[0] && gs->snap_gpu_max[0]) write_file_str(hc->gpu_max_path, gs->snap_gpu_max);
        if (hc->gpu_min_path[0] && gs->snap_gpu_min[0]) write_file_str(hc->gpu_min_path, gs->snap_gpu_min);
    }
    if (hc->has_kgsl_knobs) {
        write_file_str(GPU_FBUS, gs->snap_gpu_fbus[0] ? gs->snap_gpu_fbus : "0");
        write_file_str(GPU_FCLK, gs->snap_gpu_fclk[0] ? gs->snap_gpu_fclk : "0");
        write_file_str(GPU_BUS_SPLIT, gs->snap_gpu_bus_split[0] ? gs->snap_gpu_bus_split : "1");
        if (gs->snap_gpu_throt[0]) write_file_str(GPU_THROT, gs->snap_gpu_throt);
    }
    if (hc->is_miatoll && hc->has_ddr_l3) {
        if (gs->snap_ddr0_min[0]) write_file_str(DDR_LAT0_MIN, gs->snap_ddr0_min);
        if (gs->snap_ddr6_min[0]) write_file_str(DDR_LAT6_MIN, gs->snap_ddr6_min);
        if (gs->snap_l3_0_min[0]) write_file_str(L3_LAT0_MIN, gs->snap_l3_0_min);
        if (gs->snap_l3_6_min[0]) write_file_str(L3_LAT6_MIN, gs->snap_l3_6_min);
    }
}

static void restore_game_sched(const GameSession *gs, const HwCaps *hc) {
    if (hc->uclamp_top_min[0]) {
        write_uclamp_val(hc->uclamp_top_min, gs->snap_uclamp_top_min[0] ? gs->snap_uclamp_top_min : "0");
    }
    if (hc->uclamp_top_lat[0]) {
        write_file_str(hc->uclamp_top_lat, gs->snap_uclamp_top_lat[0] ? gs->snap_uclamp_top_lat : "0");
    }
    write_sched_migrate_pair(hc,
                             gs->snap_upmig > 0 ? gs->snap_upmig : 95,
                             gs->snap_dnmig > 0 ? gs->snap_dnmig : 85);
    if (hc->has_sched_lib) {
        write_sched_lib_val(hc, gs->snap_sched_lib);
        write_file_str(SCHED_LIB_MASK, gs->snap_sched_mask[0] ? gs->snap_sched_mask : "0");
    }
}

static void restore_game_bg(const GameSession *gs, const HwCaps *hc) {
    if (hc->uclamp_bg_max[0]) {
        write_uclamp_val(hc->uclamp_bg_max, gs->snap_uclamp_bg_max[0] ? gs->snap_uclamp_bg_max : "max");
    }
    if (hc->uclamp_sysbg_max[0]) {
        write_uclamp_val(hc->uclamp_sysbg_max, gs->snap_uclamp_sysbg_max[0] ? gs->snap_uclamp_sysbg_max : "max");
    }
    if (hc->cpuset_bg_cpus[0]) {
        if (gs->snap_cpuset_bg[0]) write_file_str(hc->cpuset_bg_cpus, gs->snap_cpuset_bg);
        else if (hc->is_miatoll) write_file_str(hc->cpuset_bg_cpus, "0-2");
    }
}

/* Stage 1 (Warm): shed GPU/DDR/bus floors while keeping light uclamp & bg isolation. */
static void apply_game_thermal_stage1(const GameSession *gs, const HwCaps *hc) {
    restore_game_gpu_ddr(gs, hc);
    if (hc->uclamp_top_min[0]) write_file_str(hc->uclamp_top_min, "15");
    if (hc->uclamp_top_lat[0]) write_file_str(hc->uclamp_top_lat, "1");
    if (hc->uclamp_bg_max[0]) write_file_str(hc->uclamp_bg_max, "35");
    if (hc->uclamp_sysbg_max[0]) write_file_str(hc->uclamp_sysbg_max, "45");
    if (hc->cpuset_bg_cpus[0] && hc->bg_cpuset_game[0]) {
        write_file_str(hc->cpuset_bg_cpus, hc->bg_cpuset_game);
    }
    long eff_up = 80, eff_dn = 65;
    compute_game_migrate_pair(gs, 80, 65, &eff_up, &eff_dn);
    write_sched_migrate_pair(hc, eff_up, eff_dn);
}

/* Stage 2 (Hot): restore GPU/DDR & top-app sched; keep bg isolation & bypass cooling. */
static void apply_game_thermal_stage2(const GameSession *gs, const HwCaps *hc) {
    restore_game_gpu_ddr(gs, hc);
    restore_game_sched(gs, hc);
    if (hc->uclamp_bg_max[0]) write_file_str(hc->uclamp_bg_max, "35");
    if (hc->uclamp_sysbg_max[0]) write_file_str(hc->uclamp_sysbg_max, "45");
    if (hc->cpuset_bg_cpus[0] && hc->bg_cpuset_game[0]) {
        write_file_str(hc->cpuset_bg_cpus, hc->bg_cpuset_game);
    }
}

static int is_thermal_failsafe_tripped(double batt_c, int skin_ok, double skin_c, int normal_charging) {
    if (batt_c >= 45.0) return 1;
    if (skin_ok && skin_c >= 54.0) return 1;
    if (normal_charging && batt_c >= 42.0) return 1;
    return 0;
}

static int is_thermal_failsafe_cleared(double batt_c, int skin_ok, double skin_c, int normal_charging) {
    if (batt_c > 42.0) return 0;
    if (skin_ok && skin_c > 50.0) return 0;
    if (normal_charging && batt_c > 39.0) return 0;
    return 1;
}

static void engage_game_thermal_unlock(GameSession *gs, const HwCaps *hc) {
    if (!gs || !hc || !hc->thermal_svc[0] || gs->thermal_unlocked) return;
    char pk[96], pv[PROP_VALUE_MAX];
    snprintf(pk, sizeof(pk), "init.svc.%s", hc->thermal_svc);
    get_prop_str(pk, pv, sizeof(pv), "");
    if (strcmp(pv, "running") != 0) return;

    FILE *tf = fopen(THERMAL_PAUSED_PATH, "w");
    if (tf) {
        fprintf(tf, "%s\n", hc->thermal_svc);
        fclose(tf);
        chmod(THERMAL_PAUSED_PATH, 0644);
    }
    char *argv[] = {"stop", (char *)hc->thermal_svc, NULL};
    if (run_exec_capture_timeout("/system/bin/stop", argv, NULL, 8) == 0) {
        gs->thermal_unlocked = 1;
        snprintf(gs->paused_thermal_svc, sizeof(gs->paused_thermal_svc), "%s", hc->thermal_svc);
    } else {
        unlink(THERMAL_PAUSED_PATH);
    }
}

static void restore_game_thermal_unlock(GameSession *gs) {
    if (!gs) return;
    if (gs->paused_thermal_svc[0]) {
        char *argv[] = {"start", gs->paused_thermal_svc, NULL};
        run_exec_capture_timeout("/system/bin/start", argv, NULL, 8);
    }
    unlink(THERMAL_PAUSED_PATH);
    gs->thermal_unlocked = 0;
    gs->paused_thermal_svc[0] = '\0';
}

static int is_game_mode_custom(const char *pkg) {
    if (!pkg || !pkg[0]) return 0;
    DynBuf out;
    db_init(&out, 512);
    char *argv[] = {"cmd", "game", "list-modes", (char *)pkg, NULL};
    int is_custom = 0;
    if (run_exec_capture_timeout("/system/bin/cmd", argv, &out, 8) == 0 && out.data) {
        if (strstr(out.data, "current mode: custom") != NULL) is_custom = 1;
    }
    db_free(&out);
    return is_custom;
}

static void snapshot_game_session(GameSession *gs, const HwCaps *hc) {
    gs->snap_uclamp_top_min[0] = '\0';
    gs->snap_uclamp_top_lat[0] = '\0';
    gs->snap_uclamp_bg_max[0] = '\0';
    gs->snap_uclamp_sysbg_max[0] = '\0';
    gs->snap_cpuset_bg[0] = '\0';
    if (hc->uclamp_top_min[0]) read_file_str(hc->uclamp_top_min, gs->snap_uclamp_top_min, sizeof(gs->snap_uclamp_top_min));
    if (hc->uclamp_top_lat[0]) read_file_str(hc->uclamp_top_lat, gs->snap_uclamp_top_lat, sizeof(gs->snap_uclamp_top_lat));
    if (hc->uclamp_bg_max[0]) read_file_str(hc->uclamp_bg_max, gs->snap_uclamp_bg_max, sizeof(gs->snap_uclamp_bg_max));
    if (hc->uclamp_sysbg_max[0]) read_file_str(hc->uclamp_sysbg_max, gs->snap_uclamp_sysbg_max, sizeof(gs->snap_uclamp_sysbg_max));
    if (hc->cpuset_bg_cpus[0]) read_file_str(hc->cpuset_bg_cpus, gs->snap_cpuset_bg, sizeof(gs->snap_cpuset_bg));

    if (hc->has_sched_migrate) {
        gs->snap_upmig = read_file_long(SCHED_UPMIG, 95);
        gs->snap_dnmig = read_file_long(SCHED_DNMIG, 85);
    }
    gs->snap_sched_lib[0] = '\0';
    gs->snap_sched_mask[0] = '\0';
    if (hc->has_sched_lib) {
        read_file_str(SCHED_LIB_NAME, gs->snap_sched_lib, sizeof(gs->snap_sched_lib));
        read_file_str(SCHED_LIB_MASK, gs->snap_sched_mask, sizeof(gs->snap_sched_mask));
    }

    gs->snap_gpu_gov[0] = '\0';
    gs->snap_gpu_min[0] = '\0';
    gs->snap_gpu_max[0] = '\0';
    if (hc->gpu_available) {
        if (hc->gpu_gov_path[0]) read_file_str(hc->gpu_gov_path, gs->snap_gpu_gov, sizeof(gs->snap_gpu_gov));
        if (hc->gpu_min_path[0]) read_file_str(hc->gpu_min_path, gs->snap_gpu_min, sizeof(gs->snap_gpu_min));
        if (hc->gpu_max_path[0]) read_file_str(hc->gpu_max_path, gs->snap_gpu_max, sizeof(gs->snap_gpu_max));
    }
    gs->snap_gpu_fbus[0] = '\0';
    gs->snap_gpu_fclk[0] = '\0';
    gs->snap_gpu_bus_split[0] = '\0';
    gs->snap_gpu_throt[0] = '\0';
    if (hc->has_kgsl_knobs) {
        read_file_str(GPU_FBUS, gs->snap_gpu_fbus, sizeof(gs->snap_gpu_fbus));
        read_file_str(GPU_FCLK, gs->snap_gpu_fclk, sizeof(gs->snap_gpu_fclk));
        read_file_str(GPU_BUS_SPLIT, gs->snap_gpu_bus_split, sizeof(gs->snap_gpu_bus_split));
        read_file_str(GPU_THROT, gs->snap_gpu_throt, sizeof(gs->snap_gpu_throt));
    }

    gs->snap_ddr0_min[0] = '\0';
    gs->snap_ddr6_min[0] = '\0';
    gs->snap_l3_0_min[0] = '\0';
    gs->snap_l3_6_min[0] = '\0';
    if (hc->is_miatoll && hc->has_ddr_l3) {
        read_file_str(DDR_LAT0_MIN, gs->snap_ddr0_min, sizeof(gs->snap_ddr0_min));
        read_file_str(DDR_LAT6_MIN, gs->snap_ddr6_min, sizeof(gs->snap_ddr6_min));
        read_file_str(L3_LAT0_MIN, gs->snap_l3_0_min, sizeof(gs->snap_l3_0_min));
        read_file_str(L3_LAT6_MIN, gs->snap_l3_6_min, sizeof(gs->snap_l3_6_min));
    }
}

static void enter_game_boost(GameSession *gs, const FlowConfig *cfg, const HwCaps *hc,
                             const char *pkg, const char *per_game_prof, int game_uid,
                             double batt_temp_c, int skin_ok, double skin_temp_c) {
    snapshot_game_session(gs, hc);
    resolve_game_profile(cfg, per_game_prof, gs->profile, sizeof(gs->profile));

    if (!cfg->game_thermal_unlock && (batt_temp_c >= 43.0 || (skin_ok && skin_temp_c >= 49.0))) {
        apply_game_thermal_stage2(gs, hc);
        gs->thermal_stage = 2;
    } else if (!cfg->game_thermal_unlock && (batt_temp_c >= 41.5 || (skin_ok && skin_temp_c >= 46.5))) {
        apply_game_thermal_stage1(gs, hc);
        gs->thermal_stage = 1;
    } else {
        apply_game_boost_stage0(gs->profile, gs, hc);
        gs->thermal_stage = 0;
    }

    gs->game_uid = game_uid;
    gs->net_boost_active = 0;
    if (cfg->game_net_boost && game_uid >= 10000) {
        char ncmd[192];
        snprintf(ncmd, sizeof(ncmd), CTL_BIN_PATH " game_net_enter %d", game_uid);
        if (run_quiet_cmd_tmo(ncmd, 15) == 0) {
            gs->net_boost_active = 1;
        }
    }

    gs->changed_dnd = 0;
    if (cfg->game_auto_dnd) {
        if (read_zen_mode() == 0) {
            run_quiet_cmd("cmd notification set_dnd priority");
            gs->changed_dnd = 1;
        }
    }

    gs->changed_bright_mode = 0;
    if (cfg->game_lock_brightness) {
        if (read_brightness_mode() == 1) {
            run_quiet_cmd("settings put system screen_brightness_mode 0");
            gs->changed_bright_mode = 1;
        }
    }

    /* Preserve custom mode when user enabled per-game render downscaling. */
    if (hc->game_mode_supported && !is_game_mode_custom(pkg)) {
        char cmd[256];
        snprintf(cmd, sizeof(cmd), "cmd game mode performance '%s'", pkg);
        run_quiet_cmd(cmd);
    }

    snprintf(gs->pkg, sizeof(gs->pkg), "%s", pkg);
    gs->active = 1;
    gs->thermal_unlocked = 0;
    gs->thermal_unlock_tripped = 0;
    gs->paused_thermal_svc[0] = '\0';
    gs->miss_ticks = 0;
    gs->screen_off_ticks = 0;
    gs->screen_off_since = 0;
    gs->active_ticks = 0;
}

static void exit_game_boost(GameSession *gs, const HwCaps *hc) {
    if (!gs->active) return;

    restore_game_thermal_unlock(gs);
    if (gs->net_boost_active) {
        run_quiet_cmd_tmo(CTL_BIN_PATH " game_net_exit", 15);
        gs->net_boost_active = 0;
    }
    restore_game_gpu_ddr(gs, hc);
    restore_game_sched(gs, hc);
    restore_game_bg(gs, hc);

    if (gs->changed_dnd) {
        run_quiet_cmd("cmd notification set_dnd off");
        gs->changed_dnd = 0;
    }
    if (gs->changed_bright_mode) {
        run_quiet_cmd("settings put system screen_brightness_mode 1");
        gs->changed_bright_mode = 0;
    }

    gs->active = 0;
    gs->thermal_stage = 0;
    gs->thermal_unlock_tripped = 0;
    gs->game_uid = -1;
    gs->pkg[0] = '\0';
    gs->profile[0] = '\0';
    gs->miss_ticks = 0;
    gs->screen_off_ticks = 0;
    gs->screen_off_since = 0;
    gs->active_ticks = 0;
}

typedef struct {
    int active;
    char applied_level[16];
    int doze_forced;
    int64_t applied_boot_s;
    char snap_cpu_max[MAX_CLUSTERS][32];
    char snap_gpu_max[32];
} BatterySaverState;

static int is_deviceidle_deep_active(void) {
    DynBuf out;
    db_init(&out, 64);
    char *argv[] = {"cmd", "deviceidle", "get", "deep", NULL};
    int rc = run_exec_capture_timeout("/system/bin/cmd", argv, &out, 5);
    int res = -1;
    if (rc == 0 && out.data) {
        char *s = out.data;
        while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') s++;
        size_t len = strlen(s);
        while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' ||
                           s[len - 1] == '\n' || s[len - 1] == '\r')) {
            s[--len] = '\0';
        }
        if (strcmp(s, "IDLE") == 0 || strcmp(s, "IDLE_MAINTENANCE") == 0) {
            res = 1;
        } else if (len > 0) {
            res = 0;
        }
    }
    db_free(&out);
    return res;
}

static int count_noncomment_lines(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[256];
    int cnt = 0;
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\r' || *p == '\0') continue;
        cnt++;
    }
    fclose(f);
    return cnt;
}

static int count_noncomment_lines_cached(const char *path) {
    static char last_path[128] = "";
    static time_t last_mt = 0;
    static off_t last_sz = -1;
    static int cached = 0;
    struct stat st;
    if (stat(path, &st) != 0) {
        last_mt = 0;
        last_sz = -1;
        cached = 0;
        return 0;
    }
    if (strcmp(path, last_path) != 0 || st.st_mtime != last_mt || st.st_size != last_sz) {
        cached = count_noncomment_lines(path);
        snprintf(last_path, sizeof(last_path), "%.127s", path);
        last_mt = st.st_mtime;
        last_sz = st.st_size;
    }
    return cached;
}

static void enter_battery_saver(BatterySaverState *bs, const char *level, const HwCaps *hc) {
    if (!bs->active) {
        for (int i = 0; i < hc->cluster_count && i < MAX_CLUSTERS; i++) {
            char p[160];
            snprintf(p, sizeof(p), "%s/scaling_max_freq", hc->clusters[i].dir);
            if (read_file_str(p, bs->snap_cpu_max[i], sizeof(bs->snap_cpu_max[i])) != 0) {
                bs->snap_cpu_max[i][0] = '\0';
            }
        }
        bs->snap_gpu_max[0] = '\0';
        if (hc->gpu_available && hc->gpu_max_path[0]) {
            read_file_str(hc->gpu_max_path, bs->snap_gpu_max, sizeof(bs->snap_gpu_max));
        }
    }

    const char *use_lvl = (level && strcmp(level, "extreme") == 0) ? "extreme" : "daily";
    int is_ext = (strcmp(use_lvl, "extreme") == 0);
    if (hc->is_miatoll) {
        if (hc->cluster_count > hc->little_idx) {
            char p[160];
            snprintf(p, sizeof(p), "%s/scaling_max_freq", hc->clusters[hc->little_idx].dir);
            write_file_str(p, is_ext ? "1516800" : "1708800");
        }
        if (hc->cluster_count > 1 && hc->big_idx != hc->little_idx) {
            char p[160];
            snprintf(p, sizeof(p), "%s/scaling_max_freq", hc->clusters[hc->big_idx].dir);
            write_file_str(p, is_ext ? "1555200" : "1843200");
        }
        if (hc->gpu_available && hc->gpu_max_path[0]) {
            write_file_str(hc->gpu_max_path, is_ext ? "430000000" : "565000000");
        }
    } else {
        double r_lit = is_ext ? 0.85 : 0.95;
        double r_big = is_ext ? 0.68 : 0.80;
        double r_gpu = is_ext ? 0.60 : 0.78;
        for (int i = 0; i < hc->cluster_count && i < MAX_CLUSTERS; i++) {
            long fmax = pick_opp_by_ratio(hc->clusters[i].opps, hc->clusters[i].opp_count,
                                          (i == hc->little_idx) ? r_lit : r_big, 1);
            if (fmax > 0) {
                char p[160];
                snprintf(p, sizeof(p), "%s/scaling_max_freq", hc->clusters[i].dir);
                write_file_long(p, fmax);
            }
        }
        if (hc->gpu_available && hc->gpu_max_path[0] && hc->gpu_opp_count > 0) {
            long gf = pick_opp_by_ratio(hc->gpu_opps, hc->gpu_opp_count, r_gpu, 1);
            if (gf > 0) write_file_long(hc->gpu_max_path, gf);
        }
    }

    run_quiet_cmd(is_ext ? (CTL_BIN_PATH " saver_apply extreme")
                         : (CTL_BIN_PATH " saver_apply daily"));
    bs->active = 1;
    bs->applied_boot_s = get_boottime_sec();
    snprintf(bs->applied_level, sizeof(bs->applied_level), "%.15s", use_lvl);
}

static void exit_battery_saver(BatterySaverState *bs, const HwCaps *hc) {
    if (!bs->active) return;
    for (int i = 0; i < hc->cluster_count && i < MAX_CLUSTERS; i++) {
        if (bs->snap_cpu_max[i][0]) {
            char p[160];
            snprintf(p, sizeof(p), "%s/scaling_max_freq", hc->clusters[i].dir);
            write_file_str(p, bs->snap_cpu_max[i]);
        }
    }
    if (hc->gpu_available && hc->gpu_max_path[0] && bs->snap_gpu_max[0]) {
        write_file_str(hc->gpu_max_path, bs->snap_gpu_max);
    }
    run_quiet_cmd(CTL_BIN_PATH " saver_restore");
    bs->active = 0;
    bs->doze_forced = 0;
    bs->applied_boot_s = 0;
    bs->applied_level[0] = '\0';
}

static void maybe_apply_pending_overlay(int screen_on, int webui_fg) {
    if (access(PENDING_OV_PATH, F_OK) != 0) return;
    if (screen_on && webui_fg) return;
    unlink(PENDING_OV_PATH);
    run_quiet_cmd(CTL_BIN_PATH " apply_overlays refresh");
}

static int is_bypass_test_active(void) {
    struct stat st;
    if (stat(BYPASS_LOCK_PATH, &st) != 0) return 0;
    time_t age = time(NULL) - st.st_mtime;
    return (age >= 0 && age < 30);
}

#define TEL_FINE_CAP 360
#define TEL_COARSE_CAP 720

typedef struct {
    long long ts;
    int ma;
    int cw;
    int dt;
} TelPoint;

typedef struct {
    TelPoint fine[TEL_FINE_CAP];
    int fine_head;
    int fine_count;
    TelPoint coarse[TEL_COARSE_CAP];
    int coarse_head;
    int coarse_count;
    long long last_coarse_ts;
    long long session_start_ts;
    long long session_end_ts;
    double ema_ma;
    long long last_ema_ts;
} TelStream;

typedef struct {
    long long last_update_ts;
    int last_usb;
    int last_soc;
    int last_target;
    double smoothed_sec;
    long displayed_sec;
} EtaSmoother;

typedef struct {
    TelStream chg;
    TelStream dis;
    int prev_usb;
    EtaSmoother eta;
    unsigned long coarse_seq;
    unsigned long saved_seq;
} TelemetryStore;

static TelemetryStore g_tel;

static void tel_push(TelPoint *buf, int cap, int *head, int *count, TelPoint pt) {
    buf[*head] = pt;
    *head = (*head + 1) % cap;
    if (*count < cap) (*count)++;
}

static void tel_load(TelemetryStore *ts, const BatteryInfo *b) {
    memset(ts, 0, sizeof(*ts));
    ts->prev_usb = b->usb_online;
    ts->eta.last_usb = b->usb_online;
    ts->eta.last_soc = b->capacity;
    ts->eta.last_target = -1;
    ts->eta.smoothed_sec = -1.0;
    ts->eta.displayed_sec = -1;
    FILE *f = fopen(TELEMETRY_CSV_PATH, "r");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "#C_SESS,", 8) == 0) {
            sscanf(line + 8, "%lld,%lld", &ts->chg.session_start_ts, &ts->chg.session_end_ts);
            continue;
        }
        if (strncmp(line, "#D_SESS,", 8) == 0) {
            sscanf(line + 8, "%lld,%lld", &ts->dis.session_start_ts, &ts->dis.session_end_ts);
            continue;
        }
        if (line[0] == '#') continue;
        char mode = '\0';
        TelPoint pt;
        if (sscanf(line, "%c,%lld,%d,%d,%d", &mode, &pt.ts, &pt.ma, &pt.cw, &pt.dt) == 5) {
            TelStream *s = (mode == 'C') ? &ts->chg : (mode == 'D' ? &ts->dis : NULL);
            if (!s) continue;
            tel_push(s->coarse, TEL_COARSE_CAP, &s->coarse_head, &s->coarse_count, pt);
            if (s->session_start_ts == 0) s->session_start_ts = pt.ts;
            s->session_end_ts = pt.ts;
            s->last_coarse_ts = pt.ts;
        }
    }
    fclose(f);
}

static void emit_csv_points(FILE *f, char mode, const TelPoint *buf, int cap, int head, int count) {
    int start = (head - count + cap) % cap;
    for (int i = 0; i < count; i++) {
        const TelPoint *p = &buf[(start + i) % cap];
        fprintf(f, "%c,%lld,%d,%d,%d\n", mode, p->ts, p->ma, p->cw, p->dt);
    }
}

static void tel_save(TelemetryStore *ts) {
    if (ts->coarse_seq == ts->saved_seq) return;
    char tmp[128];
    snprintf(tmp, sizeof(tmp), "%s.tmp", TELEMETRY_CSV_PATH);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fprintf(f, "#C_SESS,%lld,%lld\n", ts->chg.session_start_ts, ts->chg.session_end_ts);
    fprintf(f, "#D_SESS,%lld,%lld\n", ts->dis.session_start_ts, ts->dis.session_end_ts);
    emit_csv_points(f, 'C', ts->chg.coarse, TEL_COARSE_CAP, ts->chg.coarse_head, ts->chg.coarse_count);
    emit_csv_points(f, 'D', ts->dis.coarse, TEL_COARSE_CAP, ts->dis.coarse_head, ts->dis.coarse_count);
    fclose(f);
    chmod(tmp, 0644);
    if (rename(tmp, TELEMETRY_CSV_PATH) == 0) {
        ts->saved_seq = ts->coarse_seq;
    }
}

static void tel_record(TelemetryStore *ts, const BatteryInfo *b, long long now) {
    TelStream *s = b->usb_online ? &ts->chg : &ts->dis;
    if (b->usb_online != ts->prev_usb) {
        s->session_start_ts = now;
        s->last_coarse_ts = 0;
        s->ema_ma = 0.0;
        s->last_ema_ts = 0;
        memset(&ts->eta, 0, sizeof(ts->eta));
        ts->eta.last_usb = b->usb_online;
        ts->eta.last_target = -1;
        ts->eta.smoothed_sec = -1.0;
        ts->eta.displayed_sec = -1;
        ts->prev_usb = b->usb_online;
    }
    if (s->session_start_ts == 0) s->session_start_ts = now;

    int ma = 0;
    int cw = 0;
    if (b->usb_online) {
        if (b->signed_ma > 0) {
            ma = (int)b->signed_ma;
            cw = (int)(b->power_w * 100.0 + 0.5);
        }
    } else {
        if (b->signed_ma < 0) {
            ma = (int)(-b->signed_ma);
            cw = (int)(b->power_w * 100.0 + 0.5);
        }
    }
    int dt = (int)(b->temp_c * 10.0 + 0.5);

    double dt_s = (s->last_ema_ts > 0 && now > s->last_ema_ts)
                      ? (double)(now - s->last_ema_ts)
                      : 1.0;
    if (dt_s < 1.0) dt_s = 1.0;
    if (dt_s > 30.0) dt_s = 30.0;
    double tau = b->usb_online ? 25.0 : 90.0;
    double alpha = 1.0 - exp(-dt_s / tau);
    if (ma > 20) {
        s->ema_ma = (s->ema_ma <= 0.0) ? (double)ma : (s->ema_ma * (1.0 - alpha) + (double)ma * alpha);
    } else if (s->ema_ma > 0.0) {
        s->ema_ma *= (1.0 - 0.5 * alpha);
        if (s->ema_ma < 20.0) s->ema_ma = 0.0;
    }
    s->last_ema_ts = now;

    TelPoint pt = { now, ma, cw, dt };
    tel_push(s->fine, TEL_FINE_CAP, &s->fine_head, &s->fine_count, pt);
    if (s->coarse_count == 0 || now < s->last_coarse_ts || (now - s->last_coarse_ts) >= 28) {
        tel_push(s->coarse, TEL_COARSE_CAP, &s->coarse_head, &s->coarse_count, pt);
        s->last_coarse_ts = now;
        ts->coarse_seq++;
    }
    s->session_end_ts = now;
}

static long quantize_eta_sec(long sec, int coarse_steps) {
    if (sec <= 0) return -1;
    if (sec < 60L) sec = 60L;
    if (sec > 48L * 3600L) sec = 48L * 3600L;
    long step = (coarse_steps && sec >= 7200L) ? 300L : 60L;
    long q = ((sec + step / 2L) / step) * step;
    if (q < 60L) q = 60L;
    return q;
}

static double tel_window_avg_ma(const TelStream *s, long long now, long long window_sec, int min_samples) {
    if (!s || now <= 0 || window_sec <= 0) return 0.0;
    double sum = 0.0;
    int cnt = 0;
    if (s->fine_count > 0) {
        int start = (s->fine_head - s->fine_count + TEL_FINE_CAP) % TEL_FINE_CAP;
        for (int i = 0; i < s->fine_count; i++) {
            const TelPoint *p = &s->fine[(start + i) % TEL_FINE_CAP];
            if (p->ts <= now && (now - p->ts) <= window_sec && p->ma > 20) {
                int cma = p->ma;
                if (cma < 30) cma = 30;
                if (cma > 2500) cma = 2500;
                sum += (double)cma;
                cnt++;
            }
        }
    }
    if (cnt >= min_samples) return sum / (double)cnt;
    sum = 0.0;
    cnt = 0;
    if (s->coarse_count > 0) {
        int start = (s->coarse_head - s->coarse_count + TEL_COARSE_CAP) % TEL_COARSE_CAP;
        for (int i = 0; i < s->coarse_count; i++) {
            const TelPoint *p = &s->coarse[(start + i) % TEL_COARSE_CAP];
            if (p->ts <= now && (now - p->ts) <= window_sec * 2LL && p->ma > 20) {
                int cma = p->ma;
                if (cma < 30) cma = 30;
                if (cma > 2500) cma = 2500;
                sum += (double)cma;
                cnt++;
            }
        }
    }
    return (cnt >= 3) ? (sum / (double)cnt) : 0.0;
}

static void compute_eta(TelemetryStore *ts,
                        const FlowConfig *cfg,
                        const BatteryInfo *b,
                        const HealthTracker *ht,
                        const CycleState *cs,
                        const char *charge_state,
                        int full_once,
                        long long now,
                        long *out_eta_sec,
                        int *out_eta_target) {
    *out_eta_sec = -1;
    *out_eta_target = -1;
    double full_mah = (ht->sample_count > 0 && ht->real_health_mah > 1000.0)
                          ? ht->real_health_mah
                          : ((b->charge_full_uah > 0) ? (b->charge_full_uah / 1000.0) : 5000.0);
    double cur_mah = (b->charge_counter_uah > 0)
                         ? (b->charge_counter_uah / 1000.0)
                         : (full_mah * b->capacity / 100.0);
    long raw_sec = -1;
    int target_soc = -1;
    long hold_sec = 30L;
    int coarse_quant = 1;
    double prev_weight = 0.65;

    if (b->usb_online) {
        hold_sec = 15L;
        coarse_quant = 0;
        prev_weight = 0.50;
        if (strcmp(charge_state, "charging") == 0) {
            double rate = ts->chg.ema_ma;
            if (rate <= 50.0 && b->signed_ma > 50) rate = (double)b->signed_ma;
            if (rate > 50.0) {
                int tgt = (cfg->charge_limit_enabled && !full_once) ? cfg->charge_limit_stop : 100;
                if (b->capacity < tgt) {
                    double target_mah = full_mah * tgt / 100.0;
                    double rem_mah = target_mah - cur_mah;
                    if (rem_mah <= 0.0) rem_mah = full_mah * (tgt - b->capacity) / 100.0;
                    if (rem_mah > 0.0) {
                        double factor = (tgt > 85) ? 1.15 : 1.02;
                        raw_sec = (long)((rem_mah / rate) * 3600.0 * factor);
                        target_soc = tgt;
                    }
                }
            }
        }
    } else {
        target_soc = 0;
        double cycle_sot_ma = 0.0;
        if (cs->sot_meas_sec >= 120.0 && cs->sot_uah > 2000.0) {
            cycle_sot_ma = (cs->sot_uah / 1000.0) / (cs->sot_meas_sec / 3600.0);
        } else if (cs->sot_samples >= 30 && cs->sot_ma_sum > 0) {
            cycle_sot_ma = (double)cs->sot_ma_sum / (double)cs->sot_samples;
        }
        if (cycle_sot_ma > 0.0) {
            if (cycle_sot_ma < 60.0) cycle_sot_ma = 60.0;
            if (cycle_sot_ma > 2500.0) cycle_sot_ma = 2500.0;
        }

        double recent_ma = tel_window_avg_ma(&ts->dis, now, 300, 15);
        double rate = 0.0;
        if (cycle_sot_ma > 0.0 && recent_ma > 0.0) {
            rate = 0.65 * cycle_sot_ma + 0.35 * recent_ma;
        } else if (cycle_sot_ma > 0.0) {
            rate = cycle_sot_ma;
        } else if (recent_ma > 0.0) {
            rate = recent_ma;
        } else if (ts->dis.ema_ma > 40.0) {
            rate = ts->dis.ema_ma;
        } else if (b->signed_ma < -20) {
            rate = (double)(-b->signed_ma);
        }

        if (rate > 20.0 && cur_mah > 0.0) {
            raw_sec = (long)((cur_mah / rate) * 3600.0);
        }
    }

    if (raw_sec <= 0 || target_soc < 0) {
        ts->eta.smoothed_sec = -1.0;
        ts->eta.displayed_sec = -1;
        ts->eta.last_usb = b->usb_online;
        ts->eta.last_soc = b->capacity;
        ts->eta.last_target = -1;
        return;
    }

    double clamped_raw = (double)raw_sec;
    if (clamped_raw < 60.0) clamped_raw = 60.0;
    if (clamped_raw > 48.0 * 3600.0) clamped_raw = 48.0 * 3600.0;

    int mode_changed = (b->usb_online != ts->eta.last_usb) || (target_soc != ts->eta.last_target);
    int soc_changed = (b->capacity != ts->eta.last_soc);
    int need_refresh = mode_changed || soc_changed || (ts->eta.displayed_sec <= 0) ||
                       (ts->eta.last_update_ts <= 0) || (now < ts->eta.last_update_ts) ||
                       ((now - ts->eta.last_update_ts) >= hold_sec);

    if (need_refresh) {
        if (!mode_changed && ts->eta.smoothed_sec > 0.0) {
            double target_s = ts->eta.smoothed_sec * prev_weight + clamped_raw * (1.0 - prev_weight);
            double max_delta = b->usb_online ? 180.0 : (ts->eta.smoothed_sec >= 7200.0 ? 600.0 : 180.0);
            double delta = target_s - ts->eta.smoothed_sec;
            if (delta > max_delta) target_s = ts->eta.smoothed_sec + max_delta;
            if (delta < -max_delta) target_s = ts->eta.smoothed_sec - max_delta;
            ts->eta.smoothed_sec = target_s;
        } else {
            ts->eta.smoothed_sec = clamped_raw;
        }
        ts->eta.displayed_sec = quantize_eta_sec((long)(ts->eta.smoothed_sec + 0.5), coarse_quant);
        ts->eta.last_update_ts = now;
        ts->eta.last_usb = b->usb_online;
        ts->eta.last_soc = b->capacity;
        ts->eta.last_target = target_soc;
    }

    *out_eta_sec = ts->eta.displayed_sec;
    *out_eta_target = target_soc;
}

static void emit_tel_points(FILE *f, const TelPoint *buf, int cap, int head, int count) {
    fputc('[', f);
    int start = (head - count + cap) % cap;
    for (int i = 0; i < count; i++) {
        const TelPoint *p = &buf[(start + i) % cap];
        if (i > 0) fputc(',', f);
        fprintf(f, "[%lld,%d,%d,%d]", p->ts, p->ma, p->cw, p->dt);
    }
    fputc(']', f);
}

static void write_telemetry_json(const TelemetryStore *ts,
                                 const BatteryInfo *b,
                                 const char *charge_state,
                                 long eta_sec,
                                 int eta_target) {
    FILE *f = fopen(TELEMETRY_JSON_TMP, "w");
    if (!f) return;
    char esc_usb[64], esc_cs[32];
    json_escape(b->usb_type, esc_usb, sizeof(esc_usb));
    json_escape(charge_state, esc_cs, sizeof(esc_cs));
    long live_mv = (b->voltage_uv > 0 && b->voltage_uv < 20000) ? b->voltage_uv : (b->voltage_uv / 1000);
    fprintf(f,
            "{\"ts\":%lld,\"usb_online\":%s,\"usb_type\":\"%s\",\"charge_state\":\"%s\","
            "\"live_ma\":%ld,\"live_w\":%.2f,\"live_mv\":%ld,\"live_temp\":%.1f,"
            "\"eta_sec\":%ld,\"eta_target\":%d,\"chg\":{\"start_ts\":%lld,\"end_ts\":%lld,\"fine\":",
            (long long)time(NULL),
            b->usb_online ? "true" : "false", esc_usb, esc_cs,
            b->signed_ma, b->power_w, live_mv, b->temp_c,
            eta_sec, eta_target,
            ts->chg.session_start_ts, ts->chg.session_end_ts);
    emit_tel_points(f, ts->chg.fine, TEL_FINE_CAP, ts->chg.fine_head, ts->chg.fine_count);
    fprintf(f, ",\"coarse\":");
    emit_tel_points(f, ts->chg.coarse, TEL_COARSE_CAP, ts->chg.coarse_head, ts->chg.coarse_count);
    fprintf(f, "},\"dis\":{\"start_ts\":%lld,\"end_ts\":%lld,\"fine\":",
            ts->dis.session_start_ts, ts->dis.session_end_ts);
    emit_tel_points(f, ts->dis.fine, TEL_FINE_CAP, ts->dis.fine_head, ts->dis.fine_count);
    fprintf(f, ",\"coarse\":");
    emit_tel_points(f, ts->dis.coarse, TEL_COARSE_CAP, ts->dis.coarse_head, ts->dis.coarse_count);
    fprintf(f, "}}\n");
    fclose(f);
    chmod(TELEMETRY_JSON_TMP, 0644);
    rename(TELEMETRY_JSON_TMP, TELEMETRY_JSON_PATH);
}

static void read_mem_storage(long *mem_total_mb, long *mem_avail_mb,
                             long *swap_total_mb, long *swap_free_mb,
                             double *stor_total_gb, double *stor_used_gb,
                             double *stor_free_gb, int *stor_pct) {
    long mt = 0, ma = 0, st = 0, sf = 0;
    FILE *f = fopen("/proc/meminfo", "r");
    if (f) {
        char line[128];
        while (fgets(line, sizeof(line), f)) {
            if (sscanf(line, "MemTotal: %ld kB", &mt) == 1) continue;
            if (sscanf(line, "MemAvailable: %ld kB", &ma) == 1) continue;
            if (sscanf(line, "SwapTotal: %ld kB", &st) == 1) continue;
            if (sscanf(line, "SwapFree: %ld kB", &sf) == 1) continue;
        }
        fclose(f);
    }
    *mem_total_mb = mt / 1024;
    *mem_avail_mb = ma / 1024;
    *swap_total_mb = st / 1024;
    *swap_free_mb = sf / 1024;

    static time_t last_vfs_ts = 0;
    static double c_tot = 0.0, c_used = 0.0, c_free = 0.0;
    static int c_pct = 0;
    time_t vnow = time(NULL);
    if (last_vfs_ts == 0 || (vnow - last_vfs_ts) >= 30 || c_tot <= 0.0) {
        struct statvfs sv;
        if (statvfs("/data", &sv) == 0 && sv.f_blocks > 0) {
            double tot = (double)sv.f_blocks * sv.f_frsize;
            double free_b = (double)sv.f_bavail * sv.f_frsize;
            double used_b = tot - ((double)sv.f_bfree * sv.f_frsize);
            c_tot = tot / (1024.0 * 1024.0 * 1024.0);
            c_used = used_b / (1024.0 * 1024.0 * 1024.0);
            c_free = free_b / (1024.0 * 1024.0 * 1024.0);
            c_pct = (tot > 0.0) ? (int)((used_b * 100.0) / tot + 0.5) : 0;
            last_vfs_ts = vnow;
        }
    }
    *stor_total_gb = c_tot;
    *stor_used_gb = c_used;
    *stor_free_gb = c_free;
    *stor_pct = c_pct;
}

static void emit_live_body(FILE *f,
                           const HwCaps *hc,
                           const CpuLiveStats *cpu,
                           const BatteryInfo *b,
                           const CycleState *cs,
                           const HealthTracker *ht,
                           const GameSession *gs,
                           const BatterySaverState *bs,
                           int sleep_active,
                           const char *charge_state,
                           double cpu_temp,
                           double skin_temp,
                           int screen_on,
                           long mem_total_mb,
                           long mem_avail_mb,
                           long swap_total_mb,
                           long swap_free_mb,
                           double stor_total_gb,
                           double stor_used_gb,
                           double stor_free_gb,
                           int stor_pct,
                           int full_once,
                           long eta_sec,
                           int eta_target) {
    long cpu_lit_cur = 0, cpu_big_cur = 0;
    if (hc && hc->cluster_count > 0) {
        char cp[160];
        snprintf(cp, sizeof(cp), "%s/scaling_cur_freq", hc->clusters[hc->little_idx].dir);
        cpu_lit_cur = read_file_long(cp, 0) / 1000;
        if (hc->cluster_count > 1 && hc->big_idx != hc->little_idx) {
            snprintf(cp, sizeof(cp), "%s/scaling_cur_freq", hc->clusters[hc->big_idx].dir);
            cpu_big_cur = read_file_long(cp, 0) / 1000;
        }
    }
    long gpu_cur = 0;
    int gpu_busy = 0;
    if (hc && hc->gpu_available) {
        if (hc->gpu_cur_path[0]) {
            long gdiv = (hc->gpu_freq_div > 0) ? hc->gpu_freq_div : 1000000;
            gpu_cur = read_file_long(hc->gpu_cur_path, 0) / gdiv;
        }
        if (hc->gpu_busy_path[0]) {
            char busy_buf[32] = "0";
            read_file_str(hc->gpu_busy_path, busy_buf, sizeof(busy_buf));
            gpu_busy = atoi(busy_buf);
        }
    }

    long chip_full_mah = b->charge_full_uah / 1000;
    long design_mah = b->charge_full_design_uah / 1000;
    double chip_pct = (design_mah > 0) ? (chip_full_mah * 100.0 / design_mah) : 100.0;
    double ref_full_mah = (ht->sample_count > 0 && ht->real_health_mah > 1000.0)
                              ? ht->real_health_mah
                              : ((b->charge_full_uah > 0) ? (b->charge_full_uah / 1000.0) : 5020.0);
    long avg_sot_ma = (cs->sot_samples > 0) ? (long)(cs->sot_ma_sum / cs->sot_samples) : 0;
    long avg_off_ma = (cs->off_meas_sec >= 60.0 && cs->off_uah > 0.0)
                          ? (long)((cs->off_uah / 1000.0) / (cs->off_meas_sec / 3600.0) + 0.5)
                          : ((cs->off_samples > 0) ? (long)(cs->off_ma_sum / cs->off_samples) : 0);
    double sot_pct_hr = -1.0;
    if (cs->sot_meas_sec >= 30.0 && cs->sot_uah > 0.0) {
        sot_pct_hr = (cs->sot_uah / 1000.0 / ref_full_mah) * 100.0 / (cs->sot_meas_sec / 3600.0);
    } else if (avg_sot_ma > 0) {
        sot_pct_hr = ((double)avg_sot_ma / ref_full_mah) * 100.0;
    }
    double off_pct_hr = -1.0;
    if (cs->off_meas_sec >= 30.0 && cs->off_uah >= 0.0) {
        off_pct_hr = (cs->off_uah / 1000.0 / ref_full_mah) * 100.0 / (cs->off_meas_sec / 3600.0);
    } else if (avg_off_ma > 0 && cs->screen_off_sec >= 30.0) {
        off_pct_hr = ((double)avg_off_ma / ref_full_mah) * 100.0;
    }
    double deep_pct_hr = -1.0;
    if (cs->deep_meas_sec >= 30.0 && cs->deep_uah >= 0.0) {
        deep_pct_hr = (cs->deep_uah / 1000.0 / ref_full_mah) * 100.0 / (cs->deep_meas_sec / 3600.0);
    }
    double deep_sleep_pct = (cs->screen_off_sec > 5.0)
                                ? (cs->deep_sleep_sec * 100.0 / cs->screen_off_sec)
                                : 0.0;
    if (deep_sleep_pct > 100.0) deep_sleep_pct = 100.0;
    int hib_listed = count_noncomment_lines_cached(HIBLIST_PATH);

    char cores_arr[192] = {0};
    int cpos = 0;
    int ccnt = (cpu && cpu->core_count > 0 && cpu->core_count <= 16)
                   ? cpu->core_count
                   : ((hc && hc->cpu_core_count > 0 && hc->cpu_core_count <= 16) ? hc->cpu_core_count : 8);
    for (int i = 0; i < ccnt && cpos < (int)sizeof(cores_arr) - 16; i++) {
        long mhz = cpu ? cpu->core_mhz[i] : 0;
        int n = snprintf(cores_arr + cpos, sizeof(cores_arr) - (size_t)cpos,
                         "%s%ld", (i > 0) ? "," : "", mhz);
        if (n > 0) cpos += n;
    }

    char esc_status[64], esc_usb[64], esc_game[256], esc_gprof[32], esc_slvl[32], esc_ctopo[64];
    json_escape(b->status, esc_status, sizeof(esc_status));
    json_escape(b->usb_type, esc_usb, sizeof(esc_usb));
    json_escape(gs->active ? gs->pkg : "", esc_game, sizeof(esc_game));
    json_escape(gs->active ? gs->profile : "", esc_gprof, sizeof(esc_gprof));
    json_escape(bs->active ? bs->applied_level : "off", esc_slvl, sizeof(esc_slvl));
    json_escape((hc && hc->cpu_topo[0]) ? hc->cpu_topo : "6+2", esc_ctopo, sizeof(esc_ctopo));
    long v_mv = (b->voltage_uv > 0 && b->voltage_uv < 20000) ? b->voltage_uv : (b->voltage_uv / 1000);

    fprintf(f,
            "{\n"
            "  \"daemon_pid\": %d,\n"
            "  \"ts\": %lld,\n"
            "  \"screen_on\": %s,\n"
            "  \"usb_online\": %s,\n"
            "  \"usb_type\": \"%s\",\n"
            "  \"battery\": {\n"
            "    \"capacity\": %d,\n"
            "    \"status\": \"%s\",\n"
            "    \"charge_state\": \"%s\",\n"
            "    \"charging_enabled\": %d,\n"
            "    \"current_ma\": %ld,\n"
            "    \"voltage_mv\": %ld,\n"
            "    \"power_w\": %.2f,\n"
            "    \"temp_c\": %.1f,\n"
            "    \"charge_counter_mah\": %.1f,\n"
            "    \"chip_full_mah\": %ld,\n"
            "    \"design_mah\": %ld,\n"
            "    \"chip_health_pct\": %.1f,\n"
            "    \"real_health_mah\": %.0f,\n"
            "    \"real_health_pct\": %.1f,\n"
            "    \"health_samples\": %d,\n"
            "    \"health_min_dsoc\": %d,\n"
            "    \"health_active\": %s,\n"
            "    \"health_sess_start\": %d,\n"
            "    \"health_sess_peak\": %d,\n"
            "    \"health_sess_mah\": %.0f,\n"
            "    \"cycle_count\": %d,\n"
            "    \"full_once\": %s,\n"
            "    \"eta_sec\": %ld,\n"
            "    \"eta_target\": %d\n"
            "  },\n"
            "  \"cycle\": {\n"
            "    \"start_soc\": %d,\n"
            "    \"sot_sec\": %.0f,\n"
            "    \"screen_off_sec\": %.0f,\n"
            "    \"deep_sleep_sec\": %.0f,\n"
            "    \"deep_sleep_pct\": %.1f,\n"
            "    \"sot_pct_hr\": %.2f,\n"
            "    \"off_pct_hr\": %.2f,\n"
            "    \"deep_sleep_pct_hr\": %.2f,\n"
            "    \"avg_sot_ma\": %ld,\n"
            "    \"avg_off_ma\": %ld,\n"
            "    \"peak_temp_c\": %.1f\n"
            "  },\n"
            "  \"perf\": {\n"
            "    \"cpu_temp_c\": %.1f,\n"
            "    \"skin_temp_c\": %.1f,\n"
            "    \"cpu_load_pct\": %d,\n"
            "    \"cpu_cores_mhz\": [%s],\n"
            "    \"cpu_big_mask\": %u,\n"
            "    \"cpu_topo\": \"%s\",\n"
            "    \"cpu_little_mhz\": %ld,\n"
            "    \"cpu_big_mhz\": %ld,\n"
            "    \"gpu_mhz\": %ld,\n"
            "    \"gpu_busy_pct\": %d,\n"
            "    \"game_active\": %s,\n"
            "    \"game_pkg\": \"%s\",\n"
            "    \"game_profile\": \"%s\",\n"
            "    \"game_thermal_guard\": %s,\n"
            "    \"game_thermal_stage\": %d,\n"
            "    \"game_thermal_unlock_active\": %s,\n"
            "    \"game_thermal_failsafe\": %s,\n"
            "    \"game_net_boost_active\": %s,\n"
            "    \"saver_active\": %s,\n"
            "    \"saver_level\": \"%s\",\n"
            "    \"doze_forced\": %s,\n"
            "    \"sleep_active\": %s,\n"
            "    \"hib_listed\": %d\n"
            "  },\n"
            "  \"memory\": {\n"
            "    \"mem_total_mb\": %ld,\n"
            "    \"mem_avail_mb\": %ld,\n"
            "    \"swap_total_mb\": %ld,\n"
            "    \"swap_free_mb\": %ld\n"
            "  },\n"
            "  \"storage\": {\n"
            "    \"total_gb\": %.1f,\n"
            "    \"used_gb\": %.1f,\n"
            "    \"free_gb\": %.1f,\n"
            "    \"used_pct\": %d\n"
            "  }\n"
            "}",
            (int)getpid(), (long long)time(NULL),
            screen_on ? "true" : "false",
            b->usb_online ? "true" : "false", esc_usb,
            b->capacity, esc_status, charge_state, b->charging_enabled,
            b->signed_ma, v_mv, b->power_w, b->temp_c,
            b->charge_counter_uah / 1000.0, chip_full_mah, design_mah, chip_pct,
            ht->real_health_mah, ht->real_health_pct, ht->sample_count,
            HEALTH_MIN_DSOC, ht->active ? "true" : "false",
            ht->start_soc, ht->peak_soc,
            (ht->integ_mah > 0.0) ? ht->integ_mah : (ht->accum_uah / 1000.0),
            b->cycle_count, full_once ? "true" : "false", eta_sec, eta_target,
            cs->start_soc, cs->sot_sec, cs->screen_off_sec, cs->deep_sleep_sec,
            deep_sleep_pct, sot_pct_hr, off_pct_hr, deep_pct_hr,
            avg_sot_ma, avg_off_ma, cs->peak_temp_c,
            cpu_temp, skin_temp,
            cpu ? cpu->load_pct : 0, cores_arr, hc ? hc->big_cpu_mask : 0xC0U, esc_ctopo,
            cpu_lit_cur, cpu_big_cur, gpu_cur, gpu_busy,
            gs->active ? "true" : "false", esc_game, esc_gprof,
            (gs->active && gs->thermal_stage > 0) ? "true" : "false",
            gs->active ? gs->thermal_stage : 0,
            (gs->active && gs->thermal_unlocked) ? "true" : "false",
            (gs->active && gs->thermal_unlock_tripped) ? "true" : "false",
            (gs->active && gs->net_boost_active) ? "true" : "false",
            bs->active ? "true" : "false", esc_slvl,
            bs->doze_forced ? "true" : "false",
            sleep_active ? "true" : "false", hib_listed,
            mem_total_mb, mem_avail_mb, swap_total_mb, swap_free_mb,
            stor_total_gb, stor_used_gb, stor_free_gb, stor_pct);
}

static void write_live_json(const HwCaps *hw,
                            const CpuLiveStats *cpu,
                            const BatteryInfo *b,
                            const CycleState *cs,
                            const HealthTracker *ht,
                            const GameSession *gs,
                            const BatterySaverState *bs,
                            int sleep_active,
                            const char *charge_state,
                            double cpu_temp,
                            double skin_temp,
                            int screen_on,
                            long mem_total_mb,
                            long mem_avail_mb,
                            long swap_total_mb,
                            long swap_free_mb,
                            double stor_total_gb,
                            double stor_used_gb,
                            double stor_free_gb,
                            int stor_pct,
                            int full_once,
                            long eta_sec,
                            int eta_target) {
    char *mbuf = NULL;
    size_t mlen = 0;
    FILE *mf = open_memstream(&mbuf, &mlen);
    if (!mf) return;
    emit_live_body(mf, hw, cpu, b, cs, ht, gs, bs, sleep_active, charge_state, cpu_temp, skin_temp, screen_on,
                   mem_total_mb, mem_avail_mb, swap_total_mb, swap_free_mb,
                   stor_total_gb, stor_used_gb, stor_free_gb, stor_pct,
                   full_once, eta_sec, eta_target);
    fputc('\n', mf);
    fclose(mf);
    if (!mbuf) return;
    ipc_update_live_mem(mbuf, mlen);
    if (!g_test_ipc_mode) {
        FILE *f = fopen(LIVE_JSON_TMP, "w");
        if (f) {
            fwrite(mbuf, 1, mlen, f);
            fclose(f);
            chmod(LIVE_JSON_TMP, 0644);
            rename(LIVE_JSON_TMP, LIVE_JSON_PATH);
        }
    }
    free(mbuf);
}

static char g_root_mgr_pkg_cache[128] = {0};
static char g_root_mgr_label_cache[64] = "Root";
static time_t g_root_mgr_checked_ts = 0;
static time_t g_root_mgr_mtime = 0;
static off_t g_root_mgr_size = -1;

static void refresh_root_mgr_cache(int force) {
    time_t now = time(NULL);
    pthread_mutex_lock(&g_cache_mu);
    if (!force && g_root_mgr_checked_ts > 0 && now >= g_root_mgr_checked_ts &&
        (now - g_root_mgr_checked_ts) < 60) {
        pthread_mutex_unlock(&g_cache_mu);
        return;
    }
    time_t prev_mt = g_root_mgr_mtime;
    off_t prev_sz = g_root_mgr_size;
    pthread_mutex_unlock(&g_cache_mu);

    struct stat st;
    if (stat(ROOT_MGR_CACHE_PATH, &st) != 0) {
        pthread_mutex_lock(&g_cache_mu);
        g_root_mgr_pkg_cache[0] = '\0';
        snprintf(g_root_mgr_label_cache, sizeof(g_root_mgr_label_cache), "Root");
        g_root_mgr_mtime = 0;
        g_root_mgr_size = -1;
        g_root_mgr_checked_ts = now;
        pthread_mutex_unlock(&g_cache_mu);
        return;
    }
    if (!force && prev_sz >= 0 && st.st_mtime == prev_mt && st.st_size == prev_sz) {
        pthread_mutex_lock(&g_cache_mu);
        g_root_mgr_checked_ts = now;
        pthread_mutex_unlock(&g_cache_mu);
        return;
    }

    char buf[256] = {0};
    char pkg[128] = {0};
    char lbl[64] = "Root";
    if (read_file_str(ROOT_MGR_CACHE_PATH, buf, sizeof(buf)) == 0 && buf[0]) {
        char *p1 = strchr(buf, '|');
        char *p2 = p1 ? strchr(p1 + 1, '|') : NULL;
        if (p1) *p1 = '\0';
        snprintf(pkg, sizeof(pkg), "%.127s", buf);
        if (p2 && p2[1]) {
            snprintf(lbl, sizeof(lbl), "%.63s", p2 + 1);
        }
    }

    pthread_mutex_lock(&g_cache_mu);
    snprintf(g_root_mgr_pkg_cache, sizeof(g_root_mgr_pkg_cache), "%s", pkg);
    snprintf(g_root_mgr_label_cache, sizeof(g_root_mgr_label_cache), "%s", lbl);
    g_root_mgr_mtime = st.st_mtime;
    g_root_mgr_size = st.st_size;
    g_root_mgr_checked_ts = now;
    pthread_mutex_unlock(&g_cache_mu);
}

static void read_root_mgr_pkg(char *out, size_t sz) {
    if (!out || sz == 0) return;
    refresh_root_mgr_cache(0);
    pthread_mutex_lock(&g_cache_mu);
    snprintf(out, sz, "%.*s", (int)(sz - 1), g_root_mgr_pkg_cache);
    pthread_mutex_unlock(&g_cache_mu);
}

static void read_root_mgr_label(char *out, size_t sz) {
    if (!out || sz == 0) return;
    refresh_root_mgr_cache(0);
    pthread_mutex_lock(&g_cache_mu);
    snprintf(out, sz, "%.*s", (int)(sz - 1), g_root_mgr_label_cache);
    pthread_mutex_unlock(&g_cache_mu);
}

static void write_state_json(const HwCaps *hw,
                             const CpuLiveStats *cpu,
                             const FlowConfig *cfg,
                             const BatteryInfo *b,
                             const CycleState *cs,
                             const HealthTracker *ht,
                             const GameSession *gs,
                             const BatterySaverState *bs,
                             int sleep_active,
                             const char *charge_state,
                             double cpu_temp,
                             double skin_temp,
                             int screen_on,
                             long mem_total_mb,
                             long mem_avail_mb,
                             long swap_total_mb,
                             long swap_free_mb,
                             double stor_total_gb,
                             double stor_used_gb,
                             double stor_free_gb,
                             int stor_pct,
                             int full_once,
                             long eta_sec,
                             int eta_target) {
    long long zram_bytes = read_file_long("/sys/block/zram0/disksize", 0);
    char zram_raw[64] = {0}, zram_alg[32] = {0};
    read_file_str("/sys/block/zram0/comp_algorithm", zram_raw, sizeof(zram_raw));
    extract_bracketed(zram_raw, zram_alg, sizeof(zram_alg));
    long mglru = read_file_long("/sys/kernel/mm/lru_gen/enabled", 0);
    char tcp_cur[32] = {0}, io_raw[128] = {0}, io_cur[32] = {0}, cpuset_bg[32] = {0};
    read_file_str("/proc/sys/net/ipv4/tcp_congestion_control", tcp_cur, sizeof(tcp_cur));
    if (hw->io_sched_path[0]) {
        read_file_str(hw->io_sched_path, io_raw, sizeof(io_raw));
        extract_bracketed(io_raw, io_cur, sizeof(io_cur));
    }
    long wbt_us = hw->io_wbt_path[0] ? read_file_long(hw->io_wbt_path, -1) : -1;

    long su_up = -1, su_d0 = -1, su_d6 = -1;
    const ClusterInfo *cl = (hw->cluster_count > 0) ? &hw->clusters[hw->little_idx] : NULL;
    const ClusterInfo *cb = (hw->cluster_count > 1 && hw->big_idx != hw->little_idx)
                                ? &hw->clusters[hw->big_idx] : NULL;
    if (cl) {
        char p[160];
        snprintf(p, sizeof(p), "%s/schedutil/up_rate_limit_us", cl->dir);
        su_up = read_file_long(p, -1);
        snprintf(p, sizeof(p), "%s/schedutil/down_rate_limit_us", cl->dir);
        su_d0 = read_file_long(p, -1);
    }
    if (cb) {
        char p[160];
        snprintf(p, sizeof(p), "%s/schedutil/down_rate_limit_us", cb->dir);
        su_d6 = read_file_long(p, -1);
    }

    long uclamp_rt = read_file_long("/proc/sys/kernel/sched_util_clamp_min_rt_default", -1);
    long upmig = read_file_long("/proc/sys/kernel/sched_upmigrate", -1);
    long downmig = read_file_long("/proc/sys/kernel/sched_downmigrate", -1);
    long cproact = read_file_long("/proc/sys/vm/compaction_proactiveness", -1);
    long cstall = read_vmstat_long("compact_stall");
    if (hw->cpuset_bg_cpus[0]) read_file_str(hw->cpuset_bg_cpus, cpuset_bg, sizeof(cpuset_bg));

    char lmk_swap[PROP_VALUE_MAX], usap[PROP_VALUE_MAX], traced[PROP_VALUE_MAX], blur[PROP_VALUE_MAX];
    get_prop_str("ro.lmk.swap_free_low_percentage", lmk_swap, sizeof(lmk_swap), "");
    get_prop_str("dalvik.vm.usap_pool_enabled", usap, sizeof(usap), "");
    get_prop_str("persist.traced.enable", traced, sizeof(traced), "");
    get_prop_str("persist.sys.sf.disable_blurs", blur, sizeof(blur), "");

    char p0_gov[32] = {0}, p6_gov[32] = {0}, gpu_gov[48] = {0};
    long p0_min = 0, p0_max = 0, p6_min = 0, p6_max = 0, gpu_min = 0, gpu_max = 0;
    if (cl) {
        char p[160];
        snprintf(p, sizeof(p), "%s/scaling_governor", cl->dir);
        read_file_str(p, p0_gov, sizeof(p0_gov));
        snprintf(p, sizeof(p), "%s/scaling_min_freq", cl->dir);
        p0_min = read_file_long(p, 0);
        snprintf(p, sizeof(p), "%s/scaling_max_freq", cl->dir);
        p0_max = read_file_long(p, 0);
    }
    if (cb) {
        char p[160];
        snprintf(p, sizeof(p), "%s/scaling_governor", cb->dir);
        read_file_str(p, p6_gov, sizeof(p6_gov));
        snprintf(p, sizeof(p), "%s/scaling_min_freq", cb->dir);
        p6_min = read_file_long(p, 0);
        snprintf(p, sizeof(p), "%s/scaling_max_freq", cb->dir);
        p6_max = read_file_long(p, 0);
    }
    if (hw->gpu_available) {
        if (hw->gpu_gov_path[0]) read_file_str(hw->gpu_gov_path, gpu_gov, sizeof(gpu_gov));
        if (hw->gpu_min_path[0]) gpu_min = read_file_long(hw->gpu_min_path, 0);
        if (hw->gpu_max_path[0]) gpu_max = read_file_long(hw->gpu_max_path, 0);
    }

    int kcal_avail = hw->kcal_available;
    int kr = 256, kg = 256, kb = 256;
    long ksat = 255, kcont = 255, kval = 255;
    if (kcal_avail) {
        char krgb[64] = {0};
        if (read_file_str(KCAL_DIR "/kcal", krgb, sizeof(krgb)) == 0) {
            sscanf(krgb, "%d %d %d", &kr, &kg, &kb);
        }
        ksat = read_file_long(KCAL_DIR "/kcal_sat", 255);
        kcont = read_file_long(KCAL_DIR "/kcal_cont", 255);
        kval = read_file_long(KCAL_DIR "/kcal_val", 255);
    }

    char esc_kver[256], esc_dev[128], esc_llbl[96], esc_blbl[96], esc_glbl[96], esc_chg[128];
    char rm_lbl[64], esc_rm[96], rm_pkg[128], esc_rmpkg[256], esc_hla[256], esc_ime[256];
    char esc_scroll[48], esc_touch[48], esc_anim[32], esc_blur[160];
    char esc_zalg[64], esc_tcp[64], esc_io[64], esc_cpubg[64], esc_lmk[160], esc_usap[160], esc_tr[160];
    char esc_kprof[64], esc_kpres[64], esc_gblvl[64], esc_bslvl[32], esc_hibm[32], esc_ass[16], esc_ase[16], esc_lang[16];
    char esc_p0gov[64], esc_p6gov[64], esc_gpugov[96], esc_gpuback[64];
    char esc_adbmode[32], esc_adbdns[512];
    read_root_mgr_label(rm_lbl, sizeof(rm_lbl));
    read_root_mgr_pkg(rm_pkg, sizeof(rm_pkg));
    json_escape(cfg->adblock_mode, esc_adbmode, sizeof(esc_adbmode));
    json_escape(cfg->adblock_dns_host, esc_adbdns, sizeof(esc_adbdns));
    json_escape(hw->kernel_version, esc_kver, sizeof(esc_kver));
    json_escape(hw->device, esc_dev, sizeof(esc_dev));
    json_escape(hw->little_label, esc_llbl, sizeof(esc_llbl));
    json_escape(hw->big_label, esc_blbl, sizeof(esc_blbl));
    json_escape(hw->gpu_label, esc_glbl, sizeof(esc_glbl));
    json_escape(hw->chg_sw_label, esc_chg, sizeof(esc_chg));
    json_escape(rm_lbl, esc_rm, sizeof(esc_rm));
    json_escape(rm_pkg, esc_rmpkg, sizeof(esc_rmpkg));
    json_escape(hw->home_launcher, esc_hla, sizeof(esc_hla));
    json_escape(hw->ime_pkg, esc_ime, sizeof(esc_ime));
    json_escape(cfg->scroll_mode, esc_scroll, sizeof(esc_scroll));
    json_escape(cfg->touch_slop_mode, esc_touch, sizeof(esc_touch));
    json_escape(cfg->anim_scale, esc_anim, sizeof(esc_anim));
    json_escape(blur, esc_blur, sizeof(esc_blur));
    json_escape(zram_alg, esc_zalg, sizeof(esc_zalg));
    json_escape(tcp_cur, esc_tcp, sizeof(esc_tcp));
    json_escape(io_cur, esc_io, sizeof(esc_io));
    json_escape(cpuset_bg, esc_cpubg, sizeof(esc_cpubg));
    json_escape(lmk_swap, esc_lmk, sizeof(esc_lmk));
    json_escape(usap, esc_usap, sizeof(esc_usap));
    json_escape(traced, esc_tr, sizeof(esc_tr));
    json_escape(cfg->kernel_profile, esc_kprof, sizeof(esc_kprof));
    json_escape(cfg->kcal_preset, esc_kpres, sizeof(esc_kpres));
    json_escape(cfg->game_mode_level, esc_gblvl, sizeof(esc_gblvl));
    json_escape(cfg->battery_saver_level, esc_bslvl, sizeof(esc_bslvl));
    json_escape(cfg->hibernator_mode, esc_hibm, sizeof(esc_hibm));
    json_escape(cfg->auto_sleep_start, esc_ass, sizeof(esc_ass));
    json_escape(cfg->auto_sleep_end, esc_ase, sizeof(esc_ase));
    json_escape(cfg->ui_lang, esc_lang, sizeof(esc_lang));
    json_escape(p0_gov, esc_p0gov, sizeof(esc_p0gov));
    json_escape(p6_gov, esc_p6gov, sizeof(esc_p6gov));
    json_escape(gpu_gov, esc_gpugov, sizeof(esc_gpugov));
    json_escape(hw->gpu_backend, esc_gpuback, sizeof(esc_gpuback));

    char *sbuf = NULL;
    size_t slen = 0;
    FILE *f = open_memstream(&sbuf, &slen);
    if (!f) return;
    fprintf(f,
            "{\n"
            "  \"ok\": true,\n"
            "  \"version\": \"%s\",\n"
            "  \"daemon_pid\": %d,\n"
            "  \"device\": \"%s\",\n"
            "  \"sdk_int\": %d,\n"
            "  \"kernel_version\": \"%s\",\n"
            "  \"is_flow_kernel\": %s,\n"
            "  \"capabilities\": {\n"
            "    \"device\": \"%s\",\n"
            "    \"is_miatoll\": %s,\n"
            "    \"is_flow_kernel\": %s,\n"
            "    \"sdk_int\": %d,\n"
            "    \"mem_total_mb\": %ld,\n"
            "    \"cpu_clusters\": %d,\n"
            "    \"little_label\": \"%s\",\n"
            "    \"big_label\": \"%s\",\n"
            "    \"has_big_cluster\": %s,\n"
            "    \"gpu_available\": %s,\n"
            "    \"gpu_backend\": \"%s\",\n"
            "    \"gpu_label\": \"%s\",\n"
            "    \"gpu_freq_div\": %ld,\n"
            "    \"has_kgsl_knobs\": %s,\n"
            "    \"io_available\": %s,\n"
            "    \"bypass_supported\": %s,\n"
            "    \"bypass_method\": \"%s\",\n"
            "    \"cur_limit_supported\": %s,\n"
            "    \"cur_limit_mode\": \"%s\",\n"
            "    \"stock_charge_max_ma\": %ld,\n"
            "    \"kcal_available\": %s,\n"
            "    \"rro_available\": %s,\n"
            "    \"game_mode_supported\": %s,\n"
            "    \"game_downscale_supported\": %s,\n"
            "    \"soft_hib_native\": %s,\n"
            "    \"thermal_unlock_supported\": %s,\n"
            "    \"f2fs_available\": %s,\n"
            "    \"root_mgr_label\": \"%s\",\n"
            "    \"root_mgr_pkg\": \"%s\",\n"
            "    \"home_launcher\": \"%s\",\n"
            "    \"ime_pkg\": \"%s\"\n"
            "  },\n"
            "  \"live\": ",
            FLOW_ENGINE_VERSION, (int)getpid(), esc_dev, hw->sdk_int, esc_kver,
            hw->is_flow_kernel ? "true" : "false",
            esc_dev, hw->is_miatoll ? "true" : "false",
            hw->is_flow_kernel ? "true" : "false", hw->sdk_int, hw->mem_total_mb,
            hw->cluster_count, esc_llbl, esc_blbl, cb ? "true" : "false",
            hw->gpu_available ? "true" : "false", esc_gpuback, esc_glbl, hw->gpu_freq_div,
            hw->has_kgsl_knobs ? "true" : "false",
            hw->io_sched_path[0] ? "true" : "false",
            hw->bypass_supported ? "true" : "false", esc_chg,
            hw->cur_limit_supported ? "true" : "false",
            (hw->cur_limit_mode == 1) ? "qcom_restrict" : ((hw->cur_limit_mode == 2) ? "sysfs_fcc" : "none"),
            hw->stock_charge_max_ua / 1000,
            kcal_avail ? "true" : "false",
            hw->rro_available ? "true" : "false",
            hw->game_mode_supported ? "true" : "false",
            hw->game_downscale_supported ? "true" : "false",
            hw->soft_hib_native ? "true" : "false",
            hw->thermal_svc[0] ? "true" : "false",
            hw->f2fs_available ? "true" : "false",
            esc_rm, esc_rmpkg, esc_hla, esc_ime);
    emit_live_body(f, hw, cpu, b, cs, ht, gs, bs, sleep_active, charge_state, cpu_temp, skin_temp, screen_on,
                   mem_total_mb, mem_avail_mb, swap_total_mb, swap_free_mb,
                   stor_total_gb, stor_used_gb, stor_free_gb, stor_pct,
                   full_once, eta_sec, eta_target);
    fprintf(f,
            ",\n"
            "  \"memory\": {\"mem_total_mb\":%ld,\"mem_avail_mb\":%ld,\"swap_total_mb\":%ld,\"swap_free_mb\":%ld},\n"
            "  \"storage\": {\"total_gb\":%.1f,\"used_gb\":%.1f,\"free_gb\":%.1f,\"used_pct\":%d},\n"
            "  \"health_checks\": {\n"
            "    \"zram_bytes\": %lld,\n"
            "    \"zram_alg\": \"%s\",\n"
            "    \"mglru\": %ld,\n"
            "    \"tcp_cc\": \"%s\",\n"
            "    \"io_sched\": \"%s\",\n"
            "    \"wbt_us\": %ld,\n"
            "    \"schedutil_up_us\": %ld,\n"
            "    \"schedutil_down0_us\": %ld,\n"
            "    \"schedutil_down6_us\": %ld,\n"
            "    \"cpuset_bg\": \"%s\",\n"
            "    \"lmk_swap_free_low_pct\": \"%s\",\n"
            "    \"usap_pool_enabled\": \"%s\",\n"
            "    \"traced_enabled\": \"%s\",\n"
            "    \"uclamp_rt\": %ld,\n"
            "    \"sched_upmigrate\": %ld,\n"
            "    \"sched_downmigrate\": %ld,\n"
            "    \"compaction_proact\": %ld,\n"
            "    \"compact_stall\": %ld,\n"
            "    \"ui_memcg_shield\": false\n"
            "  },\n"
            "  \"tuning\": {\n",
            mem_total_mb, mem_avail_mb, swap_total_mb, swap_free_mb,
            stor_total_gb, stor_used_gb, stor_free_gb, stor_pct,
            zram_bytes, esc_zalg, mglru, esc_tcp, esc_io, wbt_us,
            su_up, su_d0, su_d6, esc_cpubg, esc_lmk, esc_usap, esc_tr,
            uclamp_rt, upmig, downmig, cproact, cstall);
    fprintf(f, "    \"cpu_little\": {\"gov\":\"%s\",\"min\":%ld,\"max\":%ld,\"avail_govs\":",
            esc_p0gov, p0_min, p0_max);
    fput_json_str(f, cl ? cl->avail_govs : "");
    fputs(",\"avail_freqs\":", f);
    fput_json_str(f, cl ? cl->avail_freqs : "");
    fprintf(f, "},\n    \"cpu_big\": {\"gov\":\"%s\",\"min\":%ld,\"max\":%ld,\"avail_govs\":",
            esc_p6gov, p6_min, p6_max);
    fput_json_str(f, cb ? cb->avail_govs : "");
    fputs(",\"avail_freqs\":", f);
    fput_json_str(f, cb ? cb->avail_freqs : "");
    fprintf(f, "},\n    \"gpu\": {\"gov\":\"%s\",\"min\":%ld,\"max\":%ld,\"avail_govs\":",
            esc_gpugov, gpu_min, gpu_max);
    fput_json_str(f, hw->gpu_avail_govs);
    fputs(",\"avail_freqs\":", f);
    fput_json_str(f, hw->gpu_avail_freqs);
    fprintf(f, "},\n    \"io_cur\": \"%s\",\"io_avail\": ", esc_io);
    fput_json_str(f, hw->io_avail);
    fprintf(f, ",\n    \"tcp_cur\": \"%s\",\"tcp_avail\": ", esc_tcp);
    fput_json_str(f, hw->tcp_avail);
    fprintf(f,
            "\n  },\n"
            "  \"kcal\": {\"available\":%s,\"r\":%d,\"g\":%d,\"b\":%d,\"sat\":%ld,\"cont\":%ld,\"val\":%ld},\n"
            "  \"rom_live\": {\"mobile_data_always_on\":\"%d\",\"anim_scale\":\"%s\",\"cached_apps_freezer\":\"%d\",\"auto_restrict_bg\":\"%s\",\"disable_blurs\":\"%s\",\"overlays_registered\":%s,\"scroll_live\":\"%s\",\"touch_live\":\"%s\"},\n",
            kcal_avail ? "true" : "false", kr, kg, kb, ksat, kcont, kval,
            cfg->mobile_data_always_on ? 1 : 0, esc_anim, cfg->app_freezer ? 1 : 0,
            cfg->auto_restrict_bg ? "true" : "false", esc_blur,
            hw->rro_available ? "true" : "false", esc_scroll, esc_touch);
    fprintf(f, "  \"cycle_history\": ");
    emit_cycle_history_json(f);
    fprintf(f, ",\n  \"charge_history\": ");
    emit_charge_history_json(f);
    fprintf(f,
            ",\n"
            "  \"config\": {\n"
            "    \"bypass_charging\": %d,\n"
            "    \"charge_limit_enabled\": %d,\n"
            "    \"charge_limit_stop\": %d,\n"
            "    \"charge_limit_resume\": %d,\n"
            "    \"charge_temp_limit_enabled\": %d,\n"
            "    \"charge_temp_limit_c\": %.0f,\n"
            "    \"charge_current_limit_ma\": %ld,\n"
            "    \"auto_bypass_game\": %d,\n"
            "    \"bypass_notify\": %d,\n"
            "    \"charge_full_notify\": %d,\n"
            "    \"charge_limit_notify\": %d,\n"
            "    \"bypass_auto_off_unplug\": %d,\n"
            "    \"temp_warn_enabled\": %d,\n"
            "    \"temp_warn_c\": %.0f,\n"
            "    \"ui_lang\": \"%s\",\n"
            "    \"game_booster_enabled\": %d,\n"
            "    \"game_mode_level\": \"%s\",\n"
            "    \"game_auto_dnd\": %d,\n"
            "    \"game_lock_brightness\": %d,\n"
            "    \"kernel_profile\": \"%s\",\n"
            "    \"kcal_preset\": \"%s\",\n"
            "    \"mobile_data_always_on\": %d,\n"
            "    \"anim_scale\": \"%s\",\n"
            "    \"scroll_mode\": \"%s\",\n"
            "    \"touch_slop_mode\": \"%s\",\n"
            "    \"disable_blurs\": %d,\n"
            "    \"auto_restrict_bg\": %d,\n"
            "    \"app_freezer\": %d,\n"
            "    \"battery_saver_enabled\": %d,\n"
            "    \"battery_saver_level\": \"%s\",\n"
            "    \"battery_saver_auto_enabled\": %d,\n"
            "    \"battery_saver_auto_pct\": %d,\n"
            "    \"battery_saver_agg_doze\": %d,\n"
            "    \"hibernator_enabled\": %d,\n"
            "    \"hibernator_mode\": \"%s\",\n"
            "    \"hibernator_delay_min\": %d,\n"
            "    \"hibernator_skip_media\": %d,\n"
            "    \"auto_sleep_enabled\": %d,\n"
            "    \"auto_sleep_start\": \"%s\",\n"
            "    \"auto_sleep_end\": \"%s\",\n"
            "    \"auto_sleep_radios\": %d,\n"
            "    \"recycle_bin_enabled\": %d,\n"
            "    \"clean_sched_enabled\": %d,\n"
            "    \"clean_sched_days\": %d,\n"
            "    \"f2fs_idle_gc_enabled\": %d,\n"
            "    \"game_thermal_unlock\": %d,\n"
            "    \"game_net_boost\": %d,\n"
            "    \"firewall_enabled\": %d,\n"
            "    \"adblock_enabled\": %d,\n"
            "    \"adblock_mode\": \"%s\",\n"
            "    \"adblock_dns_host\": \"%s\"\n"
            "  }\n"
            "}\n",
            cfg->bypass_charging, cfg->charge_limit_enabled,
            cfg->charge_limit_stop, cfg->charge_limit_resume,
            cfg->charge_temp_limit_enabled, cfg->charge_temp_limit_c,
            cfg->charge_current_limit_ma, cfg->auto_bypass_game,
            cfg->bypass_notify, cfg->charge_full_notify, cfg->charge_limit_notify,
            cfg->bypass_auto_off_unplug,
            cfg->temp_warn_enabled, cfg->temp_warn_c, esc_lang,
            cfg->game_booster_enabled, esc_gblvl,
            cfg->game_auto_dnd, cfg->game_lock_brightness, esc_kprof, esc_kpres,
            cfg->mobile_data_always_on, esc_anim,
            esc_scroll, esc_touch,
            cfg->disable_blurs, cfg->auto_restrict_bg, cfg->app_freezer,
            cfg->battery_saver_enabled, esc_bslvl,
            cfg->battery_saver_auto_enabled, cfg->battery_saver_auto_pct,
            cfg->battery_saver_agg_doze, cfg->hibernator_enabled,
            esc_hibm, cfg->hibernator_delay_min,
            cfg->hibernator_skip_media,
            cfg->auto_sleep_enabled, esc_ass,
            esc_ase, cfg->auto_sleep_radios,
            cfg->recycle_bin_enabled, cfg->clean_sched_enabled,
            cfg->clean_sched_days, cfg->f2fs_idle_gc_enabled,
            cfg->game_thermal_unlock, cfg->game_net_boost,
            cfg->firewall_enabled, cfg->adblock_enabled,
            esc_adbmode, esc_adbdns);
    fclose(f);
    if (sbuf) {
        ipc_update_state_mem(sbuf, slen);
        if (!g_test_ipc_mode) {
            FILE *wf = fopen(STATE_JSON_TMP, "w");
            if (wf) {
                fwrite(sbuf, 1, slen, wf);
                fclose(wf);
                chmod(STATE_JSON_TMP, 0644);
                rename(STATE_JSON_TMP, STATE_JSON_PATH);
            }
        }
        free(sbuf);
    }
}

/* Returns 0 if no steady notification needed, 1 for SoC refresh (>=5% delta). */
static int notify_steady_due(int cur_soc,
                             int last_soc,
                             int game_active,
                             time_t now,
                             time_t last_ensure) {
    (void)game_active;
    (void)now;
    (void)last_ensure;
    if (last_soc < 0 || abs(cur_soc - last_soc) >= 5) return 1;
    return 0;
}

static void sync_bypass_notification(const FlowConfig *cfg,
                                     const BatteryInfo *b,
                                     const GameSession *gs,
                                     const char *charge_state,
                                     int screen_on,
                                     time_t now,
                                     int *cur_state,
                                     int *last_soc,
                                     time_t *last_ensure) {
    int desired = 0; /* 0=none, 1=active, 2=game, 3=limit (ONLY when USB plugged in) */
    if (cfg->bypass_notify && b->usb_online) {
        if (strcmp(charge_state, "bypass") == 0) {
            desired = cfg->bypass_charging ? 1 : 2;
        } else if (strcmp(charge_state, "limit_reached") == 0 && !cfg->charge_limit_notify) {
            desired = 3;
        }
    }

    const char *mode_str = (desired == 1) ? "active" : (desired == 2 ? "game" : "limit");
    char cmd[192];

    if (desired != *cur_state) {
        if (desired == 0) {
            run_quiet_cmd(CTL_BIN_PATH " notify_bypass clear");
            *last_soc = -1;
        } else {
            snprintf(cmd, sizeof(cmd), CTL_BIN_PATH " notify_bypass %s %d %ld",
                     mode_str, b->capacity, b->signed_ma);
            run_quiet_cmd(cmd);
            *last_soc = b->capacity;
        }
        *last_ensure = now;
        *cur_state = desired;
        return;
    }

    if (desired != 0 && screen_on) {
        int due = notify_steady_due(b->capacity, *last_soc, gs->active, now, *last_ensure);
        if (due == 1) {
            snprintf(cmd, sizeof(cmd), CTL_BIN_PATH " notify_bypass %s %d %ld",
                     mode_str, b->capacity, b->signed_ma);
            run_quiet_cmd(cmd);
            *last_soc = b->capacity;
            *last_ensure = now;
        } else if (due == 2) {
            snprintf(cmd, sizeof(cmd), CTL_BIN_PATH " notify_bypass ensure %s %d %ld",
                     mode_str, b->capacity, b->signed_ma);
            run_quiet_cmd(cmd);
            *last_ensure = now;
        }
    }
}

static void sync_saver_notification(const BatteryInfo *b,
                                    const BatterySaverState *bs,
                                    int sleep_active,
                                    int game_active,
                                    int screen_on,
                                    time_t now,
                                    int *cur_state,
                                    int *last_soc,
                                    time_t *last_ensure) {
    /* Ongoing notification shown ONLY when Battery Saver (or Auto-Sleep saver) is active. */
    int desired = 0; /* 0=none, 1=daily, 2=extreme, 3=sleep */
    if (bs->active) {
        if (sleep_active) desired = 3;
        else if (strcmp(bs->applied_level, "extreme") == 0) desired = 2;
        else desired = 1;
    }

    const char *lvl = (desired == 3) ? "sleep" : ((desired == 2) ? "extreme" : "daily");
    char cmd[192];

    if (desired != *cur_state) {
        if (desired == 0) {
            run_quiet_cmd(CTL_BIN_PATH " notify_saver clear");
            *last_soc = -1;
        } else {
            snprintf(cmd, sizeof(cmd), CTL_BIN_PATH " notify_saver %s %d %ld",
                     lvl, b->capacity, b->signed_ma);
            run_quiet_cmd(cmd);
            *last_soc = b->capacity;
        }
        *last_ensure = now;
        *cur_state = desired;
        return;
    }

    if (desired != 0 && screen_on) {
        int due = notify_steady_due(b->capacity, *last_soc, game_active, now, *last_ensure);
        if (due == 1) {
            snprintf(cmd, sizeof(cmd), CTL_BIN_PATH " notify_saver %s %d %ld",
                     lvl, b->capacity, b->signed_ma);
            run_quiet_cmd(cmd);
            *last_soc = b->capacity;
            *last_ensure = now;
        } else if (due == 2) {
            snprintf(cmd, sizeof(cmd), CTL_BIN_PATH " notify_saver ensure %s %d %ld",
                     lvl, b->capacity, b->signed_ma);
            run_quiet_cmd(cmd);
            *last_ensure = now;
        }
    }
}

/* ============================================================================
 * Embedded Localhost HTTP/JSON IPC & Native Memory / Storage / File / Hib Inspectors
 * Strictly bound to 127.0.0.1:<ephemeral_port> with per-boot 256-bit X-Flow-Token.
 * Zero root elevation required inside the Companion App.
 * ============================================================================ */

static const HwCaps *g_hw_ptr = NULL;
static int g_ipc_listen_fd = -1;
static pthread_t g_ipc_thread;
static int g_ipc_thread_started = 0;

typedef struct {
    char *data;
    size_t len;
    time_t ts;
    int ttl;
} IpcCache;

static IpcCache g_cache_storage = {NULL, 0, 0, 30};
static IpcCache g_cache_stor_apps = {NULL, 0, 0, 20};
static IpcCache g_cache_clean_scan = {NULL, 0, 0, 120};
static IpcCache g_cache_apps = {NULL, 0, 0, 20};
static IpcCache g_cache_game_state = {NULL, 0, 0, 20};
static IpcCache g_cache_doze_wl = {NULL, 0, 0, 15};
static IpcCache g_cache_batt_details = {NULL, 0, 0, 10};
static IpcCache g_cache_disabled_pkgs = {NULL, 0, 0, 15};
static IpcCache g_cache_firewall = {NULL, 0, 0, 15};
static IpcCache g_cache_adblock = {NULL, 0, 0, 20};
static IpcCache g_cache_appctrl = {NULL, 0, 0, 20};

static void ipc_update_live_mem(const char *data, size_t len) {
    if (!data || len == 0) return;
    char *cp = malloc(len + 1);
    if (!cp) return;
    memcpy(cp, data, len);
    cp[len] = '\0';
    pthread_mutex_lock(&g_ipc_mu);
    free(g_live_ram_json);
    g_live_ram_json = cp;
    g_live_ram_len = len;
    pthread_mutex_unlock(&g_ipc_mu);
}

static void ipc_update_state_mem(const char *data, size_t len) {
    if (!data || len == 0) return;
    char *cp = malloc(len + 1);
    if (!cp) return;
    memcpy(cp, data, len);
    cp[len] = '\0';
    pthread_mutex_lock(&g_ipc_mu);
    free(g_state_ram_json);
    g_state_ram_json = cp;
    g_state_ram_len = len;
    pthread_mutex_unlock(&g_ipc_mu);
}

static void wait_for_cfg_reload_done(unsigned long target_seq, int timeout_ms) {
    if (target_seq == 0 || timeout_ms <= 0) return;
    struct timespec start_ts;
    clock_gettime(CLOCK_MONOTONIC, &start_ts);
    while (!g_stop) {
        pthread_mutex_lock(&g_ipc_mu);
        unsigned long done = g_cfg_reload_done_seq;
        pthread_mutex_unlock(&g_ipc_mu);
        if (done >= target_seq) break;
        struct timespec now_ts;
        clock_gettime(CLOCK_MONOTONIC, &now_ts);
        if (timespec_diff_sec(&now_ts, &start_ts) * 1000.0 >= (double)timeout_ms) break;
        struct timespec req = {0, 15000000L};
        nanosleep(&req, NULL);
    }
}

static void cache_clear_one(IpcCache *c) {
    free(c->data);
    c->data = NULL;
    c->len = 0;
    c->ts = 0;
}

static void dirsz_cache_clear(void);

static void ipc_invalidate_caches(const char *scope) {
    pthread_mutex_lock(&g_cache_mu);
    if (!scope || strcmp(scope, "all") == 0) {
        cache_clear_one(&g_cache_storage);
        cache_clear_one(&g_cache_stor_apps);
        cache_clear_one(&g_cache_clean_scan);
        cache_clear_one(&g_cache_apps);
        cache_clear_one(&g_cache_game_state);
        cache_clear_one(&g_cache_doze_wl);
        cache_clear_one(&g_cache_batt_details);
        cache_clear_one(&g_cache_disabled_pkgs);
        cache_clear_one(&g_cache_firewall);
        cache_clear_one(&g_cache_adblock);
        cache_clear_one(&g_cache_appctrl);
        g_root_mgr_checked_ts = 0;
        dirsz_cache_clear();
    } else if (strcmp(scope, "storage") == 0) {
        cache_clear_one(&g_cache_storage);
        cache_clear_one(&g_cache_stor_apps);
        cache_clear_one(&g_cache_clean_scan);
        dirsz_cache_clear();
    } else if (strcmp(scope, "hib") == 0 || strcmp(scope, "apps") == 0) {
        cache_clear_one(&g_cache_apps);
        cache_clear_one(&g_cache_game_state);
        cache_clear_one(&g_cache_disabled_pkgs);
        cache_clear_one(&g_cache_stor_apps);
        cache_clear_one(&g_cache_firewall);
        cache_clear_one(&g_cache_appctrl);
    } else if (strcmp(scope, "doze") == 0) {
        cache_clear_one(&g_cache_doze_wl);
    } else if (strcmp(scope, "firewall") == 0) {
        cache_clear_one(&g_cache_firewall);
    } else if (strcmp(scope, "adblock") == 0) {
        cache_clear_one(&g_cache_adblock);
    } else if (strcmp(scope, "appctrl") == 0) {
        cache_clear_one(&g_cache_appctrl);
        cache_clear_one(&g_cache_apps);
        cache_clear_one(&g_cache_disabled_pkgs);
        cache_clear_one(&g_cache_stor_apps);
    }
    pthread_mutex_unlock(&g_cache_mu);
}

static char *cache_get_copy(IpcCache *c, time_t now, size_t *out_len) {
    char *ret = NULL;
    pthread_mutex_lock(&g_cache_mu);
    if (c->data && c->len > 0 && now >= c->ts && (now - c->ts) < c->ttl) {
        ret = malloc(c->len + 1);
        if (ret) {
            memcpy(ret, c->data, c->len);
            ret[c->len] = '\0';
            if (out_len) *out_len = c->len;
        }
    }
    pthread_mutex_unlock(&g_cache_mu);
    return ret;
}

static void cache_put_copy(IpcCache *c, const char *data, size_t len, time_t now) {
    if (!data || len == 0) return;
    char *cp = malloc(len + 1);
    if (!cp) return;
    memcpy(cp, data, len);
    cp[len] = '\0';
    pthread_mutex_lock(&g_cache_mu);
    free(c->data);
    c->data = cp;
    c->len = len;
    c->ts = now;
    pthread_mutex_unlock(&g_cache_mu);
}

static void update_qs_snapshot(const FlowConfig *cfg,
                               const BatteryInfo *b,
                               const BatterySaverState *bs,
                               const GameSession *gs,
                               int sleep_active,
                               const char *charge_state) {
    int hib_n = count_noncomment_lines_cached(HIBLIST_PATH);
    pthread_mutex_lock(&g_ipc_mu);
    g_qs_snap.bypass_charging = cfg->bypass_charging;
    g_qs_snap.bypass_supported = g_hw_ptr ? g_hw_ptr->bypass_supported : 1;
    g_qs_snap.usb_online = b->usb_online;
    snprintf(g_qs_snap.charge_state, sizeof(g_qs_snap.charge_state), "%.31s",
             charge_state ? charge_state : "discharging");
    g_qs_snap.saver_active = bs->active;
    g_qs_snap.battery_saver_enabled = cfg->battery_saver_enabled;
    g_qs_snap.battery_saver_auto_enabled = cfg->battery_saver_auto_enabled;
    snprintf(g_qs_snap.battery_saver_level, sizeof(g_qs_snap.battery_saver_level),
             "%.15s", cfg->battery_saver_level);
    g_qs_snap.auto_sleep_active = sleep_active;
    snprintf(g_qs_snap.scroll_mode, sizeof(g_qs_snap.scroll_mode), "%.31s", cfg->scroll_mode);
    g_qs_snap.hibernator_enabled = cfg->hibernator_enabled;
    g_qs_snap.hib_listed = hib_n;
    g_qs_snap.game_booster_enabled = cfg->game_booster_enabled;
    g_qs_snap.game_active = gs->active;
    snprintf(g_qs_snap.game_pkg, sizeof(g_qs_snap.game_pkg), "%.127s",
             gs->active ? gs->pkg : "");
    snprintf(g_qs_snap.game_mode_level, sizeof(g_qs_snap.game_mode_level), "%.31s",
             cfg->game_mode_level);
    g_qs_snap.capacity = b->capacity;
    g_qs_snap.signed_ma = b->signed_ma;
    g_qs_snap.temp_c = b->temp_c;
    pthread_mutex_unlock(&g_ipc_mu);
}

static int const_time_eq(const char *a, const char *b, size_t n) {
    if (!a || !b || strlen(a) != n || strlen(b) != n) return 0;
    unsigned char diff = 0;
    for (size_t i = 0; i < n; i++) {
        diff |= (unsigned char)a[i] ^ (unsigned char)b[i];
    }
    return diff == 0;
}

static int gen_random_hex_token(char out_hex[65]) {
    unsigned char raw[32];
    int fd = open("/dev/urandom", O_RDONLY);
    if (fd >= 0) {
        ssize_t got = 0;
        while (got < (ssize_t)sizeof(raw)) {
            ssize_t r = read(fd, raw + got, sizeof(raw) - (size_t)got);
            if (r <= 0) break;
            got += r;
        }
        close(fd);
        if (got == (ssize_t)sizeof(raw)) {
            static const char hx[] = "0123456789abcdef";
            for (int i = 0; i < 32; i++) {
                out_hex[i * 2] = hx[(raw[i] >> 4) & 0xF];
                out_hex[i * 2 + 1] = hx[raw[i] & 0xF];
            }
            out_hex[64] = '\0';
            return 0;
        }
    }
    srand((unsigned int)(time(NULL) ^ getpid()));
    for (int i = 0; i < 64; i++) {
        out_hex[i] = "0123456789abcdef"[rand() & 0xF];
    }
    out_hex[64] = '\0';
    return 0;
}

static void sync_companion_ipc_file(int force) {
    static uid_t last_uid = (uid_t)-1;
    if (g_test_ipc_mode || g_ipc_port <= 0 || !g_ipc_token[0]) return;

    const char *data_dir = COMPANION_DATA_DIR;
    struct stat st;
    if (lstat(data_dir, &st) != 0 || !S_ISDIR(st.st_mode)) {
        data_dir = "/data/data/" COMPANION_PKG;
        if (lstat(data_dir, &st) != 0 || !S_ISDIR(st.st_mode)) return;
    }

    char files_dir[256], ipc_path[280], ipc_tmp[296];
    snprintf(files_dir, sizeof(files_dir), "%s/files", data_dir);
    snprintf(ipc_path, sizeof(ipc_path), "%s/.flow_ipc.json", files_dir);
    snprintf(ipc_tmp, sizeof(ipc_tmp), "%s/.flow_ipc.json.tmp", files_dir);

    char se_ctx[256] = {0};
    ssize_t se_len = lgetxattr(data_dir, "security.selinux", se_ctx, sizeof(se_ctx) - 1);
    if (se_len < 0) se_len = 0;

    struct stat fst;
    if (lstat(files_dir, &fst) != 0) {
        if (mkdir(files_dir, 0700) == 0 && lstat(files_dir, &fst) == 0 && S_ISDIR(fst.st_mode)) {
            chown(files_dir, st.st_uid, st.st_gid);
            chmod(files_dir, 0700);
            if (se_len > 0) lsetxattr(files_dir, "security.selinux", se_ctx, (size_t)se_len, 0);
        } else {
            return;
        }
    } else {
        if (!S_ISDIR(fst.st_mode)) return;
        ssize_t fse = lgetxattr(files_dir, "security.selinux", se_ctx, sizeof(se_ctx) - 1);
        if (fse > 0) se_len = fse;
    }

    struct stat ist;
    int need = force || (st.st_uid != last_uid) || (lstat(ipc_path, &ist) != 0) ||
               !S_ISREG(ist.st_mode) || (ist.st_uid != st.st_uid) || ((ist.st_mode & 0777) != 0600);
    if (!need) return;

    unlink(ipc_tmp);
    int fd = open(ipc_tmp, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (fd < 0) return;
    char body[256];
    int blen = snprintf(body, sizeof(body),
                        "{\"port\":%d,\"token\":\"%s\",\"version\":\"%s\"}\n",
                        g_ipc_port, g_ipc_token, FLOW_ENGINE_VERSION);
    if (blen > 0 && (size_t)blen < sizeof(body)) {
        ssize_t w = write(fd, body, (size_t)blen);
        (void)w;
    }
    fchown(fd, st.st_uid, st.st_gid);
    fchmod(fd, 0600);
    if (se_len > 0) fsetxattr(fd, "security.selinux", se_ctx, (size_t)se_len, 0);
    close(fd);
    if (rename(ipc_tmp, ipc_path) == 0) {
        last_uid = st.st_uid;
    } else {
        unlink(ipc_tmp);
    }

    /* Root-only diagnostic port file (never writes token!) */
    unlink(IPC_META_PATH ".tmp");
    int mfd = open(IPC_META_PATH ".tmp", O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    if (mfd >= 0) {
        dprintf(mfd, "PORT=%d\nPID=%d\n", g_ipc_port, (int)getpid());
        close(mfd);
        chmod(IPC_META_PATH ".tmp", 0600);
        rename(IPC_META_PATH ".tmp", IPC_META_PATH);
    }
}

static int is_valid_pkg_name(const char *s) {
    if (!s) return 0;
    size_t len = strlen(s);
    if (len < 3 || len > 120) return 0;
    if (s[0] == '.' || s[len - 1] == '.') return 0;
    int has_dot = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '.') {
            if (s[i - 1] == '.') return 0;
            has_dot = 1;
            continue;
        }
        if (isalnum(c) || c == '_') continue;
        return 0;
    }
    return has_dot;
}

static int is_protected_pkg(const char *pkg, const HwCaps *hw) {
    if (!pkg || !pkg[0]) return 1;
    static const char *const exact_prot[] = {
        "android", "system_server", "com.android.systemui", "com.flow.app",
        "com.android.phone", "com.android.deskclock", "com.google.android.deskclock",
        "com.android.launcher3", "com.termux", "me.weishu.kernelsu",
        "com.rifsxd.ksunext", "me.bmax.apatch", "com.topjohnwu.magisk",
        "io.github.huskydg.magisk", "com.dergoogler.mmrl", "io.github.a13e300.ksuwebui",
        NULL
    };
    for (int i = 0; exact_prot[i]; i++) {
        if (strcmp(pkg, exact_prot[i]) == 0) return 1;
    }
    if (strncmp(pkg, "com.sukisu.", 11) == 0 ||
        strncmp(pkg, "com.android.providers.", 22) == 0 ||
        strcasestr(pkg, "bakasu") != NULL) {
        return 1;
    }
    if (hw) {
        if (hw->home_launcher[0] && strcmp(pkg, hw->home_launcher) == 0) return 1;
        if (hw->ime_pkg[0] && strcmp(pkg, hw->ime_pkg) == 0) return 1;
    }
    pthread_mutex_lock(&g_cache_mu);
    int dyn_match = ((g_dyn_home[0] && strcmp(pkg, g_dyn_home) == 0) ||
                     (g_dyn_ime[0] && strcmp(pkg, g_dyn_ime) == 0));
    pthread_mutex_unlock(&g_cache_mu);
    if (dyn_match) return 1;
    char rmp[128] = {0};
    read_root_mgr_pkg(rmp, sizeof(rmp));
    if (rmp[0] && strcmp(pkg, rmp) == 0) return 1;
    return 0;
}

static int is_safe_ctl_arg(const char *s, int allow_empty) {
    if (!s) return 0;
    size_t len = strlen(s);
    if (len == 0) return allow_empty;
    if (len > 256) return 0;
    if (strstr(s, "..") != NULL) return 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (isalnum(c) || c == '.' || c == '_' || c == ':' || c == '/' || c == '+' || c == '-') {
            continue;
        }
        return 0;
    }
    return 1;
}

static int run_am_arg2(const char *subcmd, const char *pkg, const char *arg3) {
    if (arg3) {
        char *argv[] = {"am", (char *)subcmd, (char *)pkg, (char *)arg3, NULL};
        return run_exec_capture_timeout("/system/bin/am", argv, NULL, 15);
    }
    char *argv[] = {"am", (char *)subcmd, (char *)pkg, NULL};
    return run_exec_capture_timeout("/system/bin/am", argv, NULL, 15);
}

/* Minimal JSON body extractors (bounded, safe for Android package/file payloads). */
static const char *skip_ws(const char *p) {
    while (p && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')) p++;
    return p;
}

static const char *find_json_key_val(const char *json, const char *key) {
    if (!json || !key) return NULL;
    char pat[96];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    size_t plen = strlen(pat);
    const char *p = json;
    int in_str = 0;
    while (*p) {
        if (*p == '\\' && p[1]) {
            p += 2;
            continue;
        }
        if (*p == '"') {
            if (!in_str && strncmp(p, pat, plen) == 0) {
                const char *after = skip_ws(p + plen);
                if (*after == ':') return skip_ws(after + 1);
            }
            in_str = !in_str;
        }
        p++;
    }
    return NULL;
}

static const char *parse_json_string_val(const char *p, char *out, size_t out_sz) {
    if (!p || *p != '"' || !out || out_sz == 0) return NULL;
    p++;
    size_t j = 0;
    while (*p && *p != '"') {
        unsigned char c = (unsigned char)*p;
        if (c == '\\' && p[1]) {
            p++;
            unsigned char e = (unsigned char)*p;
            if (e == 'u' && isxdigit((unsigned char)p[1]) && isxdigit((unsigned char)p[2]) &&
                isxdigit((unsigned char)p[3]) && isxdigit((unsigned char)p[4])) {
                char hx[5] = {p[1], p[2], p[3], p[4], '\0'};
                unsigned int cp = (unsigned int)strtoul(hx, NULL, 16);
                p += 4;
                if (cp >= 0xD800 && cp <= 0xDBFF && p[1] == '\\' && p[2] == 'u' &&
                    isxdigit((unsigned char)p[3]) && isxdigit((unsigned char)p[4]) &&
                    isxdigit((unsigned char)p[5]) && isxdigit((unsigned char)p[6])) {
                    char lhx[5] = {p[3], p[4], p[5], p[6], '\0'};
                    unsigned int lo = (unsigned int)strtoul(lhx, NULL, 16);
                    if (lo >= 0xDC00 && lo <= 0xDFFF) {
                        cp = 0x10000U + (((cp - 0xD800U) << 10) | (lo - 0xDC00U));
                        p += 6;
                    }
                }
                if (cp == 0) {
                    /* ignore NUL */
                } else if (cp < 0x80) {
                    if (j + 1 >= out_sz) { out[0] = '\0'; return NULL; }
                    out[j++] = (char)cp;
                } else if (cp < 0x800) {
                    if (j + 2 >= out_sz) { out[0] = '\0'; return NULL; }
                    out[j++] = (char)(0xC0 | (cp >> 6));
                    out[j++] = (char)(0x80 | (cp & 0x3F));
                } else if (cp < 0x10000) {
                    if (j + 3 >= out_sz) { out[0] = '\0'; return NULL; }
                    out[j++] = (char)(0xE0 | (cp >> 12));
                    out[j++] = (char)(0x80 | ((cp >> 6) & 0x3F));
                    out[j++] = (char)(0x80 | (cp & 0x3F));
                } else if (cp <= 0x10FFFF) {
                    if (j + 4 >= out_sz) { out[0] = '\0'; return NULL; }
                    out[j++] = (char)(0xF0 | (cp >> 18));
                    out[j++] = (char)(0x80 | ((cp >> 12) & 0x3F));
                    out[j++] = (char)(0x80 | ((cp >> 6) & 0x3F));
                    out[j++] = (char)(0x80 | (cp & 0x3F));
                }
            } else {
                char rep = (char)e;
                if (e == 'n') rep = '\n';
                else if (e == 'r') rep = '\r';
                else if (e == 't') rep = '\t';
                else if (e == 'b') rep = '\b';
                else if (e == 'f') rep = '\f';
                if (j + 1 >= out_sz) { out[0] = '\0'; return NULL; }
                out[j++] = rep;
            }
        } else {
            if (j + 1 >= out_sz) { out[0] = '\0'; return NULL; }
            out[j++] = (char)c;
        }
        p++;
    }
    out[j] = '\0';
    return (*p == '"') ? (p + 1) : NULL;
}

static int json_get_str(const char *json, const char *key, char *out, size_t out_sz) {
    out[0] = '\0';
    const char *v = find_json_key_val(json, key);
    if (!v || *v != '"') return -1;
    return parse_json_string_val(v, out, out_sz) ? 0 : -1;
}

static int json_get_bool_int(const char *json, const char *key, int def_val) {
    const char *v = find_json_key_val(json, key);
    if (!v) return def_val;
    if (strncmp(v, "true", 4) == 0) return 1;
    if (strncmp(v, "false", 5) == 0) return 0;
    if (isdigit((unsigned char)*v) || *v == '-') return atoi(v);
    return def_val;
}

static int json_get_str_array(const char *json, const char *key,
                              char out[][PATH_MAX], int max_items) {
    const char *v = find_json_key_val(json, key);
    if (!v || *v != '[') return 0;
    v++;
    int cnt = 0;
    while (*v && cnt < max_items) {
        v = skip_ws(v);
        if (*v == ']') break;
        if (*v == ',') {
            v++;
            continue;
        }
        if (*v != '"') break;
        const char *next = parse_json_string_val(v, out[cnt], PATH_MAX);
        if (!next) break;
        cnt++;
        v = next;
    }
    return cnt;
}

static void url_decode(const char *src, char *dst, size_t dst_sz) {
    size_t j = 0;
    for (size_t i = 0; src && src[i] && j + 1 < dst_sz; i++) {
        if (src[i] == '%' && isxdigit((unsigned char)src[i + 1]) &&
            isxdigit((unsigned char)src[i + 2])) {
            char hx[3] = {src[i + 1], src[i + 2], '\0'};
            char val = (char)strtol(hx, NULL, 16);
            if (val != '\0') dst[j++] = val;
            i += 2;
        } else if (src[i] == '+') {
            dst[j++] = ' ';
        } else {
            dst[j++] = src[i];
        }
    }
    dst[j] = '\0';
}

static int query_get_param(const char *query, const char *name, char *out, size_t out_sz) {
    out[0] = '\0';
    if (!query || !name) return -1;
    size_t nlen = strlen(name);
    const char *p = query;
    while (*p) {
        const char *amp = strchr(p, '&');
        size_t seg_len = amp ? (size_t)(amp - p) : strlen(p);
        if (seg_len > nlen && strncmp(p, name, nlen) == 0 && p[nlen] == '=') {
            size_t vlen = seg_len - nlen - 1;
            char raw[PATH_MAX];
            if (vlen >= sizeof(raw)) vlen = sizeof(raw) - 1;
            memcpy(raw, p + nlen + 1, vlen);
            raw[vlen] = '\0';
            url_decode(raw, out, out_sz);
            return 0;
        }
        if (!amp) break;
        p = amp + 1;
    }
    return -1;
}

/* ---- Native Memory Inspector (/api/memory, /api/memory/action) ---- */
typedef struct {
    int pid;
    uid_t uid;
    long oom_adj;
    long threads;
    double cpu_sec;
    double pss_mb;
    double rss_mb;
    double swap_mb;
    char pkg[MAX_PKG_LEN];
    char name[160];
    char state[16];
    int user_app;
    int prot;
} ProcMemEntry;

static int cmp_proc_pss_desc(const void *a, const void *b) {
    const ProcMemEntry *pa = (const ProcMemEntry *)a;
    const ProcMemEntry *pb = (const ProcMemEntry *)b;
    if (pb->pss_mb > pa->pss_mb) return 1;
    if (pb->pss_mb < pa->pss_mb) return -1;
    return pb->pid - pa->pid;
}

static long load_top_app_pids(int *out_pids, int max_n) {
    if (!g_hw_ptr || !g_hw_ptr->top_app_procs[0]) return 0;
    FILE *f = fopen(g_hw_ptr->top_app_procs, "r");
    if (!f) return 0;
    char line[32];
    int cnt = 0;
    while (fgets(line, sizeof(line), f) && cnt < max_n) {
        int p = atoi(line);
        if (p > 1) out_pids[cnt++] = p;
    }
    fclose(f);
    return cnt;
}

static int pid_in_list(int pid, const int *list, long cnt) {
    for (long i = 0; i < cnt; i++) {
        if (list[i] == pid) return 1;
    }
    return 0;
}

static int cgroup_events_is_frozen(const char *ev_path) {
    FILE *ef = fopen(ev_path, "r");
    if (!ef) return 0;
    char line[64];
    int frozen = 0;
    while (fgets(line, sizeof(line), ef)) {
        if (strncmp(line, "frozen ", 7) == 0) {
            if (line[7] == '1') frozen = 1;
            break;
        }
    }
    fclose(ef);
    return frozen;
}

static int is_cgroup_frozen(uid_t uid, int pid) {
    char path[256], val[16];
    snprintf(path, sizeof(path), "/proc/%d/cgroup", pid);
    FILE *cf = fopen(path, "r");
    if (cf) {
        char line[256];
        while (fgets(line, sizeof(line), cf)) {
            if (strncmp(line, "0::", 3) != 0) continue;
            char *rel = line + 3;
            size_t rlen = strlen(rel);
            while (rlen > 0 && (rel[rlen - 1] == '\n' || rel[rlen - 1] == '\r')) rel[--rlen] = '\0';
            if (rel[0] == '/' && rel[1] != '\0' && strstr(rel, "..") == NULL) {
                char fpath[320];
                snprintf(fpath, sizeof(fpath), "/sys/fs/cgroup%s/cgroup.freeze", rel);
                if (read_file_str(fpath, val, sizeof(val)) == 0 && val[0] == '1') {
                    fclose(cf);
                    return 1;
                }
                snprintf(fpath, sizeof(fpath), "/sys/fs/cgroup%s/cgroup.events", rel);
                if (cgroup_events_is_frozen(fpath)) {
                    fclose(cf);
                    return 1;
                }
            }
            break;
        }
        fclose(cf);
    }
    snprintf(path, sizeof(path), "/sys/fs/cgroup/apps/uid_%u/pid_%d/cgroup.freeze",
             (unsigned int)uid, pid);
    if (read_file_str(path, val, sizeof(val)) == 0 && val[0] == '1') return 1;
    snprintf(path, sizeof(path), "/sys/fs/cgroup/apps/uid_%u/pid_%d/cgroup.events",
             (unsigned int)uid, pid);
    if (cgroup_events_is_frozen(path)) return 1;
    snprintf(path, sizeof(path), "/sys/fs/cgroup/apps/uid_%u/cgroup.freeze", (unsigned int)uid);
    if (read_file_str(path, val, sizeof(val)) == 0 && val[0] == '1') return 1;
    snprintf(path, sizeof(path), "/sys/fs/cgroup/uid_%u/pid_%d/cgroup.freeze",
             (unsigned int)uid, pid);
    if (read_file_str(path, val, sizeof(val)) == 0 && val[0] == '1') return 1;
    snprintf(path, sizeof(path), "/sys/fs/cgroup/uid_%u/pid_%d/cgroup.events",
             (unsigned int)uid, pid);
    if (cgroup_events_is_frozen(path)) return 1;
    snprintf(path, sizeof(path), "/sys/fs/cgroup/uid_%u/cgroup.freeze", (unsigned int)uid);
    if (read_file_str(path, val, sizeof(val)) == 0 && val[0] == '1') return 1;
    return 0;
}

#define MAX_INSTALLED_CAP 16384

static int cmp_str_ptr(const void *a, const void *b) {
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

static void free_pkg_list(char **pkgs, int cnt) {
    if (!pkgs) return;
    for (int i = 0; i < cnt; i++) free(pkgs[i]);
    free(pkgs);
}

static int append_pkg_list_item(char ***arr, int *cnt, int *cap, const char *pkg) {
    if (!pkg || !is_valid_pkg_name(pkg)) return 0;
    if (*cnt >= *cap) {
        if (*cap >= MAX_INSTALLED_CAP) return -1;
        int ncap = (*cap) * 2;
        if (ncap > MAX_INSTALLED_CAP) ncap = MAX_INSTALLED_CAP;
        char **na = realloc(*arr, (size_t)ncap * sizeof(char *));
        if (!na) return -1;
        *arr = na;
        *cap = ncap;
    }
    char *dp = strdup(pkg);
    if (!dp) return -1;
    (*arr)[(*cnt)++] = dp;
    return 0;
}

static int sort_dedup_pkg_list(char **pkgs, int cnt) {
    if (!pkgs || cnt <= 0) return 0;
    qsort(pkgs, (size_t)cnt, sizeof(char *), cmp_str_ptr);
    int u = 0;
    for (int i = 0; i < cnt; i++) {
        if (u == 0 || strcmp(pkgs[u - 1], pkgs[i]) != 0) {
            pkgs[u++] = pkgs[i];
        } else {
            free(pkgs[i]);
        }
    }
    return u;
}

static int load_running_pkgs_proc(char ***out_pkgs, int *out_cnt) {
    *out_pkgs = NULL;
    *out_cnt = 0;
    int cap = 128, cnt = 0;
    char **pkgs = calloc((size_t)cap, sizeof(char *));
    if (!pkgs) return -1;

    DIR *pd = opendir("/proc");
    if (pd) {
        struct dirent *de;
        while ((de = readdir(pd)) != NULL) {
            const char *dn = de->d_name;
            if (!isdigit((unsigned char)dn[0])) continue;
            int all_dig = 1;
            for (const char *q = dn; *q; q++) {
                if (!isdigit((unsigned char)*q)) { all_dig = 0; break; }
            }
            if (!all_dig) continue;

            char spath[64], stbuf[128];
            snprintf(spath, sizeof(spath), "/proc/%s/stat", dn);
            if (read_file_str(spath, stbuf, sizeof(stbuf)) == 0) {
                char *rp = strrchr(stbuf, ')');
                if (rp && rp[1] == ' ' && rp[2] == 'Z') continue;
            }

            snprintf(spath, sizeof(spath), "/proc/%s/cmdline", dn);
            int fd = open(spath, O_RDONLY);
            if (fd < 0) continue;
            char cmd[192];
            ssize_t cn = read(fd, cmd, sizeof(cmd) - 1);
            close(fd);
            if (cn <= 0) continue;
            cmd[cn] = '\0';
            if (cmd[0] == '\0' || cmd[0] == '/') continue;
            char *colon = strchr(cmd, ':');
            if (colon) *colon = '\0';
            if (is_valid_pkg_name(cmd)) {
                if (append_pkg_list_item(&pkgs, &cnt, &cap, cmd) != 0) break;
            }
        }
        closedir(pd);
    }

    cnt = sort_dedup_pkg_list(pkgs, cnt);
    *out_pkgs = pkgs;
    *out_cnt = cnt;
    return 0;
}

static char **g_u3p_pkgs = NULL;
static int g_u3p_cnt = 0;
static time_t g_u3p_ts = 0;

static int get_user_3p_pkgs_copy(char ***out_pkgs, int ttl_sec) {
    *out_pkgs = NULL;
    time_t now = time(NULL);
    int need_refresh = 0;
    pthread_mutex_lock(&g_cache_mu);
    if (!g_u3p_pkgs || g_u3p_cnt == 0 || now < g_u3p_ts || (now - g_u3p_ts) >= ttl_sec) {
        need_refresh = 1;
    }
    pthread_mutex_unlock(&g_cache_mu);

    if (need_refresh) {
        int cap = 256, cnt = 0;
        char **fresh = calloc((size_t)cap, sizeof(char *));
        if (fresh) {
            DynBuf u3;
            db_init(&u3, 4096);
            char *u3argv[] = {"pm", "list", "packages", "-3", NULL};
            if (run_exec_capture_timeout("/system/bin/pm", u3argv, &u3, 15) == 0 && u3.data) {
                for (char *p = u3.data; p && *p;) {
                    char *nl = strchr(p, '\n');
                    if (nl) *nl = '\0';
                    if (strncmp(p, "package:", 8) == 0) p += 8;
                    size_t l = strlen(p);
                    while (l > 0 && (p[l - 1] == '\r' || p[l - 1] == ' ')) p[--l] = '\0';
                    if (p[0] && append_pkg_list_item(&fresh, &cnt, &cap, p) != 0) break;
                    p = nl ? (nl + 1) : NULL;
                }
            }
            db_free(&u3);
            if (cnt > 0) {
                cnt = sort_dedup_pkg_list(fresh, cnt);
                pthread_mutex_lock(&g_cache_mu);
                free_pkg_list(g_u3p_pkgs, g_u3p_cnt);
                g_u3p_pkgs = fresh;
                g_u3p_cnt = cnt;
                g_u3p_ts = time(NULL);
                pthread_mutex_unlock(&g_cache_mu);
            } else {
                free_pkg_list(fresh, cnt);
            }
        }
    }

    int snap_cnt = 0;
    pthread_mutex_lock(&g_cache_mu);
    if (g_u3p_pkgs && g_u3p_cnt > 0) {
        char **cp = malloc((size_t)g_u3p_cnt * sizeof(char *));
        if (cp) {
            for (int i = 0; i < g_u3p_cnt; i++) {
                cp[snap_cnt] = strdup(g_u3p_pkgs[i]);
                if (!cp[snap_cnt]) break;
                snap_cnt++;
            }
            *out_pkgs = cp;
        }
    }
    pthread_mutex_unlock(&g_cache_mu);
    return snap_cnt;
}

static void handle_api_memory(DynBuf *resp) {
    long mem_total_kb = 0, mem_avail_kb = 0, swap_total_kb = 0, swap_free_kb = 0;
    long buffers_kb = 0, cached_kb = 0;
    FILE *mf = fopen("/proc/meminfo", "r");
    if (mf) {
        char line[160];
        while (fgets(line, sizeof(line), mf)) {
            if (strncmp(line, "MemTotal:", 9) == 0) mem_total_kb = atol(line + 9);
            else if (strncmp(line, "MemAvailable:", 13) == 0) mem_avail_kb = atol(line + 13);
            else if (strncmp(line, "SwapTotal:", 10) == 0) swap_total_kb = atol(line + 10);
            else if (strncmp(line, "SwapFree:", 9) == 0) swap_free_kb = atol(line + 9);
            else if (strncmp(line, "Buffers:", 8) == 0) buffers_kb = atol(line + 8);
            else if (strncmp(line, "Cached:", 7) == 0) cached_kb = atol(line + 7);
        }
        fclose(mf);
    }

    unsigned long long z_orig = 0, z_compr = 0, z_ram = 0;
    {
        char zbuf[256] = {0};
        if (read_file_str("/sys/block/zram0/mm_stat", zbuf, sizeof(zbuf)) == 0) {
            sscanf(zbuf, "%llu %llu %llu", &z_orig, &z_compr, &z_ram);
        }
    }

    long clk_tck = sysconf(_SC_CLK_TCK);
    if (clk_tck <= 0) clk_tck = 100;

    long page_sz = sysconf(_SC_PAGESIZE);
    long page_kb = (page_sz > 1024) ? (page_sz / 1024) : 4;

    int top_pids[128];
    long top_cnt = load_top_app_pids(top_pids, 128);
    char **u3p_pkgs = NULL;
    int u3p_cnt = get_user_3p_pkgs_copy(&u3p_pkgs, 30);

    ProcMemEntry *procs = calloc(1024, sizeof(ProcMemEntry));
    int pcnt = 0;
    double apps_pss_mb = 0.0;

    DIR *pd = opendir("/proc");
    if (pd && procs) {
        struct dirent *de;
        while ((de = readdir(pd)) != NULL && pcnt < 1024) {
            const char *dn = de->d_name;
            if (!isdigit((unsigned char)dn[0])) continue;
            int all_dig = 1;
            for (const char *q = dn; *q; q++) {
                if (!isdigit((unsigned char)*q)) { all_dig = 0; break; }
            }
            if (!all_dig) continue;
            int pid = atoi(dn);
            if (pid <= 1) continue;

            char path[96], cmd[192];
            snprintf(path, sizeof(path), "/proc/%d/cmdline", pid);
            int cfd = open(path, O_RDONLY);
            if (cfd < 0) continue;
            ssize_t cn = read(cfd, cmd, sizeof(cmd) - 1);
            close(cfd);
            if (cn <= 0) continue;
            cmd[cn] = '\0';
            if (cmd[0] == '\0') continue;

            /* Strip path prefix for native helpers, keep Android package/process cleanly. */
            const char *disp = cmd;
            if (cmd[0] == '/') {
                const char *sl = strrchr(cmd, '/');
                if (sl && sl[1]) disp = sl + 1;
            }

            long uid_val = 0, vm_rss_kb = 0, vm_swap_kb = 0;
            snprintf(path, sizeof(path), "/proc/%d/status", pid);
            FILE *sf = fopen(path, "r");
            if (!sf) continue;
            char sline[192];
            while (fgets(sline, sizeof(sline), sf)) {
                if (strncmp(sline, "Uid:", 4) == 0) uid_val = atol(sline + 4);
                else if (strncmp(sline, "VmRSS:", 6) == 0) vm_rss_kb = atol(sline + 6);
                else if (strncmp(sline, "VmSwap:", 7) == 0) vm_swap_kb = atol(sline + 7);
            }
            fclose(sf);
            if (vm_rss_kb <= 0) continue;

            char st_ch = 'S';
            unsigned long long utime = 0, stime = 0;
            long threads = 1;
            snprintf(path, sizeof(path), "/proc/%d/stat", pid);
            char stbuf[512] = {0};
            if (read_file_str(path, stbuf, sizeof(stbuf)) == 0) {
                char *rp = strrchr(stbuf, ')');
                if (rp && rp[1] == ' ' && rp[2] != '\0' && rp[3] == ' ') {
                    st_ch = rp[2];
                    const char *tp = rp + 4;
                    int field = 2; /* field 1 was state */
                    while (*tp) {
                        while (*tp == ' ') tp++;
                        if (!*tp) break;
                        if (field == 12) utime = strtoull(tp, NULL, 10);
                        else if (field == 13) stime = strtoull(tp, NULL, 10);
                        else if (field == 18) { threads = atol(tp); break; }
                        while (*tp && *tp != ' ') tp++;
                        field++;
                    }
                }
            }

            snprintf(path, sizeof(path), "/proc/%d/oom_score_adj", pid);
            long oom = read_file_long(path, 999);

            long pss_kb = vm_rss_kb, rss_kb = vm_rss_kb, swappss_kb = vm_swap_kb;
            snprintf(path, sizeof(path), "/proc/%d/statm", pid);
            char smbuf[96] = {0};
            if (read_file_str(path, smbuf, sizeof(smbuf)) == 0) {
                long m_tot = 0, m_res = 0, m_shr = 0;
                if (sscanf(smbuf, "%ld %ld %ld", &m_tot, &m_res, &m_shr) == 3 && m_res > 0) {
                    long res_kb = m_res * page_kb;
                    long shr_kb = (m_shr > 0 && m_shr <= m_res) ? (m_shr * page_kb) : 0;
                    long priv_kb = res_kb - shr_kb;
                    rss_kb = res_kb;
                    /* Android shares Zygote/framework clean pages across ~4+ procs; 1/3 shared closely approximates PSS without VMA lock walks. */
                    pss_kb = priv_kb + (shr_kb / 3);
                }
            }

            ProcMemEntry *e = &procs[pcnt++];
            memset(e, 0, sizeof(*e));
            e->pid = pid;
            e->uid = (uid_t)uid_val;
            e->oom_adj = oom;
            e->threads = threads > 0 ? threads : 1;
            e->cpu_sec = (double)(utime + stime) / (double)clk_tck;
            e->pss_mb = (double)pss_kb / 1024.0;
            e->rss_mb = (double)rss_kb / 1024.0;
            e->swap_mb = (double)swappss_kb / 1024.0;
            snprintf(e->name, sizeof(e->name), "%.159s", disp);
            snprintf(e->pkg, sizeof(e->pkg), "%.127s", disp);
            char *colon = strchr(e->pkg, ':');
            if (colon) *colon = '\0';

            const char *ek = e->pkg;
            if (u3p_cnt > 0 && u3p_pkgs) {
                e->user_app = (uid_val >= 10000 &&
                               bsearch(&ek, u3p_pkgs, (size_t)u3p_cnt, sizeof(char *), cmp_str_ptr) != NULL);
            } else {
                e->user_app = (uid_val >= 10000 && strchr(e->pkg, '.') != NULL &&
                               strcmp(e->pkg, "com.android.systemui") != 0);
            }
            e->prot = is_protected_pkg(e->pkg, g_hw_ptr);

            if (st_ch == 'T') {
                snprintf(e->state, sizeof(e->state), "frozen");
            } else if (uid_val >= 10000 && is_cgroup_frozen((uid_t)uid_val, pid)) {
                snprintf(e->state, sizeof(e->state), "paused");
            } else if (oom <= 100 || pid_in_list(pid, top_pids, top_cnt)) {
                snprintf(e->state, sizeof(e->state), "foreground");
            } else if (oom <= 500) {
                snprintf(e->state, sizeof(e->state), "service");
            } else {
                snprintf(e->state, sizeof(e->state), "cached");
            }

            if (e->user_app) apps_pss_mb += e->pss_mb;
        }
    }
    if (pd) closedir(pd);

    if (pcnt > 1) qsort(procs, (size_t)pcnt, sizeof(ProcMemEntry), cmp_proc_pss_desc);

    double total_mb = (double)mem_total_kb / 1024.0;
    double avail_mb = (double)mem_avail_kb / 1024.0;
    double used_mb = total_mb - avail_mb;
    if (used_mb < 0.0) used_mb = 0.0;
    double swap_tot_mb = (double)swap_total_kb / 1024.0;
    double swap_used_mb = (double)(swap_total_kb - swap_free_kb) / 1024.0;
    if (swap_used_mb < 0.0) swap_used_mb = 0.0;
    double zram_orig_mb = (z_orig > 0) ? ((double)z_orig / 1048576.0) : swap_used_mb;
    double zram_compr_mb = (z_compr > 0) ? ((double)z_compr / 1048576.0) : (swap_used_mb * 0.35);
    double zram_ram_mb = (z_ram > 0) ? ((double)z_ram / 1048576.0) : zram_compr_mb;
    double zram_ratio = (zram_compr_mb > 0.1) ? (zram_orig_mb / zram_compr_mb) : 1.0;

    if (apps_pss_mb > used_mb) apps_pss_mb = used_mb;
    double sys_mb = used_mb - apps_pss_mb - zram_ram_mb;
    if (sys_mb < 0.0) sys_mb = 0.0;

    db_printf(resp,
              "{\"ok\":true,\"ts\":%lld,\"mem_total_mb\":%.0f,\"mem_avail_mb\":%.0f,"
              "\"mem_used_mb\":%.0f,\"apps_mb\":%.1f,\"zram_ram_mb\":%.1f,"
              "\"sys_mb\":%.1f,\"free_mb\":%.1f,\"buffers_mb\":%.1f,\"cached_mb\":%.1f,"
              "\"swap_total_mb\":%.0f,\"swap_used_mb\":%.1f,"
              "\"zram_orig_mb\":%.1f,\"zram_compr_mb\":%.1f,\"zram_ratio\":%.2f,"
              "\"proc_total\":%d,\"processes\":[",
              (long long)time(NULL), total_mb, avail_mb, used_mb, apps_pss_mb,
              zram_ram_mb, sys_mb, avail_mb,
              (double)buffers_kb / 1024.0, (double)cached_kb / 1024.0,
              swap_tot_mb, swap_used_mb, zram_orig_mb, zram_compr_mb, zram_ratio, pcnt);

    int emit_n = (pcnt < 160) ? pcnt : 160;
    for (int i = 0; i < emit_n; i++) {
        ProcMemEntry *e = &procs[i];
        if (i > 0) db_append_n(resp, ",", 1);
        db_printf(resp, "{\"pid\":%d,\"uid\":%u,\"pkg\":", e->pid, (unsigned int)e->uid);
        db_append_json_str(resp, e->pkg);
        db_append(resp, ",\"name\":");
        db_append_json_str(resp, e->name);
        db_printf(resp,
                  ",\"pss_mb\":%.1f,\"rss_mb\":%.1f,\"swap_mb\":%.1f,"
                  "\"threads\":%ld,\"cpu_sec\":%.1f,\"oom\":%ld,\"state\":\"%s\","
                  "\"user_app\":%s,\"protected\":%s}",
                  e->pss_mb, e->rss_mb, e->swap_mb, e->threads, e->cpu_sec,
                  e->oom_adj, e->state, e->user_app ? "true" : "false",
                  e->prot ? "true" : "false");
    }
    db_append(resp, "]}");
    free(procs);
    free_pkg_list(u3p_pkgs, u3p_cnt);
}

static long read_mem_avail_kb_now(void) {
    FILE *mf = fopen("/proc/meminfo", "r");
    if (!mf) return 0;
    char line[128];
    long val = 0;
    while (fgets(line, sizeof(line), mf)) {
        if (strncmp(line, "MemAvailable:", 13) == 0) {
            val = atol(line + 13);
            break;
        }
    }
    fclose(mf);
    return val;
}

static void handle_api_memory_action(const char *body, DynBuf *resp, int *http_code) {
    char action[32], pkg[160];
    if (json_get_str(body, "action", action, sizeof(action)) != 0) {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"missing_action\"}");
        return;
    }
    if (strcmp(action, "trim") == 0) {
        long before_kb = read_mem_avail_kb_now();
        if (!g_test_ipc_mode) {
            sync();
            write_file_str("/proc/sys/vm/drop_caches", "1");
        }
        long after_kb = read_mem_avail_kb_now();
        double freed_mb = (double)(after_kb - before_kb) / 1024.0;
        if (freed_mb < 0.0) freed_mb = 0.0;
        db_printf(resp, "{\"ok\":true,\"action\":\"trim\",\"freed_mb\":%.1f,\"avail_mb\":%.0f}",
                  freed_mb, (double)after_kb / 1024.0);
        return;
    }
    if (json_get_str(body, "pkg", pkg, sizeof(pkg)) != 0 || !is_valid_pkg_name(pkg)) {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"invalid_pkg\"}");
        return;
    }
    if (is_protected_pkg(pkg, g_hw_ptr)) {
        *http_code = 403;
        db_append(resp, "{\"ok\":false,\"err\":\"protected_pkg\"}");
        return;
    }
    if (g_test_ipc_mode) {
        db_printf(resp, "{\"ok\":true,\"action\":\"%s\",\"pkg\":", action);
        db_append_json_str(resp, pkg);
        db_append(resp, ",\"dry_run\":true}");
        return;
    }
    if (strcmp(action, "force_stop") == 0) {
        int rc = run_am_arg2("force-stop", pkg, NULL);
        if (rc == 0) {
            db_append(resp, "{\"ok\":true,\"action\":\"force_stop\",\"pkg\":");
            db_append_json_str(resp, pkg);
            db_append(resp, "}");
        } else {
            *http_code = 500;
            db_append(resp, "{\"ok\":false,\"err\":\"force_stop_failed\"}");
        }
        return;
    }
    if (strcmp(action, "freeze") == 0 || strcmp(action, "unfreeze") == 0) {
        pthread_mutex_lock(&g_ctl_mu);
        char *argv[] = {"sh", CTL_BIN_PATH, "freeze_toggle", pkg, action, NULL};
        int rc = run_exec_capture("/system/bin/sh", argv, resp);
        pthread_mutex_unlock(&g_ctl_mu);
        ipc_invalidate_caches("hib");
        if (resp->len == 0) {
            *http_code = (rc == 0) ? 200 : 500;
            db_printf(resp, "{\"ok\":%s,\"action\":\"%s\"}", (rc == 0) ? "true" : "false", action);
        } else if (rc != 0 && *http_code == 200) {
            *http_code = 400;
        }
        return;
    }
    *http_code = 400;
    db_append(resp, "{\"ok\":false,\"err\":\"unknown_action\"}");
}

/* ---- Native Storage Breakdown (/api/storage/breakdown) & CX File Manager (/api/files/...) ---- */
static const char *get_sdcard_root(char out[PATH_MAX]) {
    if (realpath("/storage/emulated/0", out) != NULL) return out;
    snprintf(out, PATH_MAX, "/storage/emulated/0");
    return out;
}

#define MAX_STOR_VOLS 8
typedef struct {
    char id[48];
    char label[64];
    char path[PATH_MAX];
    unsigned long long total_b;
    unsigned long long used_b;
    unsigned long long free_b;
    double used_pct;
} StorageVol;

static int is_path_within_root(const char *p, const char *root) {
    if (!p || !root || !root[0]) return 0;
    size_t rlen = strlen(root);
    return (strcmp(p, root) == 0 ||
            (strncmp(p, root, rlen) == 0 && p[rlen] == '/'));
}

static int is_safe_vol_dirname(const char *name) {
    if (!name || !name[0]) return 0;
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0 ||
        strcmp(name, "emulated") == 0 || strcmp(name, "self") == 0) return 0;
    size_t len = strlen(name);
    if (len < 2 || len >= 32) return 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)name[i];
        if (!isalnum(c) && c != '-' && c != '_') return 0;
    }
    return 1;
}

static int discover_storage_volumes(StorageVol vols[MAX_STOR_VOLS]) {
    int n = 0;
    memset(vols, 0, sizeof(StorageVol) * MAX_STOR_VOLS);

    char root[PATH_MAX];
    get_sdcard_root(root);
    struct statvfs sv;
    snprintf(vols[n].id, sizeof(vols[n].id), "internal");
    snprintf(vols[n].label, sizeof(vols[n].label), "Main Storage");
    snprintf(vols[n].path, sizeof(vols[n].path), "%s", root);
    if (statvfs("/data", &sv) == 0 && sv.f_blocks > 0) {
        unsigned long long tot = (unsigned long long)sv.f_frsize * (unsigned long long)sv.f_blocks;
        unsigned long long avail = (unsigned long long)sv.f_frsize * (unsigned long long)sv.f_bavail;
        unsigned long long bfree = (unsigned long long)sv.f_frsize * (unsigned long long)sv.f_bfree;
        unsigned long long used = (tot > bfree) ? (tot - bfree) : 0ULL;
        vols[n].total_b = tot;
        vols[n].free_b = avail;
        vols[n].used_b = used;
        vols[n].used_pct = (tot > 0) ? ((double)used * 100.0 / (double)tot) : 0.0;
    }
    n++;

    struct stat st_stor;
    if (stat("/storage", &st_stor) == 0) {
        DIR *d = opendir("/storage");
        if (d) {
            struct dirent *de;
            while ((de = readdir(d)) != NULL && n < MAX_STOR_VOLS) {
                if (!is_safe_vol_dirname(de->d_name)) continue;
                char vp[PATH_MAX];
                if (snprintf(vp, sizeof(vp), "/storage/%s", de->d_name) >= (int)sizeof(vp)) continue;
                struct stat vst;
                if (lstat(vp, &vst) != 0 || !S_ISDIR(vst.st_mode) || S_ISLNK(vst.st_mode)) continue;
                if (vst.st_dev == st_stor.st_dev) continue;
                struct statvfs vsv;
                if (statvfs(vp, &vsv) != 0 || vsv.f_blocks == 0) continue;
                unsigned long long tot = (unsigned long long)vsv.f_frsize * (unsigned long long)vsv.f_blocks;
                unsigned long long avail = (unsigned long long)vsv.f_frsize * (unsigned long long)vsv.f_bavail;
                unsigned long long bfree = (unsigned long long)vsv.f_frsize * (unsigned long long)vsv.f_bfree;
                unsigned long long used = (tot > bfree) ? (tot - bfree) : 0ULL;
                snprintf(vols[n].id, sizeof(vols[n].id), "sd_%s", de->d_name);
                snprintf(vols[n].label, sizeof(vols[n].label), "SD Card (%s)", de->d_name);
                snprintf(vols[n].path, sizeof(vols[n].path), "%s", vp);
                vols[n].total_b = tot;
                vols[n].free_b = avail;
                vols[n].used_b = used;
                vols[n].used_pct = (tot > 0) ? ((double)used * 100.0 / (double)tot) : 0.0;
                n++;
            }
            closedir(d);
        }
    }
    return n;
}

static int path_allowed_in_vols(const char *p, const StorageVol *vols, int nvols) {
    for (int i = 0; i < nvols; i++) {
        if (is_path_within_root(p, vols[i].path)) return 1;
    }
    return 0;
}

static int is_any_volume_root(const char *p, const StorageVol *vols, int nvols) {
    for (int i = 0; i < nvols; i++) {
        if (strcmp(p, vols[i].path) == 0) return 1;
    }
    return 0;
}

static int match_volume_root_for_path(const char *clean_path, char *out_vroot, size_t sz) {
    StorageVol vols[MAX_STOR_VOLS];
    int n = discover_storage_volumes(vols);
    for (int i = 0; i < n; i++) {
        if (is_path_within_root(clean_path, vols[i].path)) {
            snprintf(out_vroot, sz, "%s", vols[i].path);
            return 0;
        }
    }
    get_sdcard_root(out_vroot);
    return -1;
}

static int is_in_flow_trash(const char *clean_path) {
    if (!clean_path) return 0;
    return (strstr(clean_path, "/.flow_trash/") != NULL ||
            (strlen(clean_path) >= 12 &&
             strcmp(clean_path + strlen(clean_path) - 12, "/.flow_trash") == 0));
}

/* mode: 0 = existing resolved target (realpath), 1 = allow non-existent leaf, 2 = allow leaf symlink without dereferencing */
static int sanitize_sdcard_path_mode(const char *in, char *out, size_t out_sz, int mode, int *out_errno) {
    if (out_errno) *out_errno = EINVAL;
    if (!in || !in[0] || !out || out_sz < 32) return -1;
    StorageVol vols[MAX_STOR_VOLS];
    int nvols = discover_storage_volumes(vols);
    const char *root = vols[0].path;

    char work[PATH_MAX];
    if (strcmp(in, "/sdcard") == 0) {
        snprintf(work, sizeof(work), "%s", root);
    } else if (strncmp(in, "/sdcard/", 8) == 0) {
        snprintf(work, sizeof(work), "%s/%s", root, in + 8);
    } else {
        snprintf(work, sizeof(work), "%s", in);
    }

    char resolved[PATH_MAX];
    if (mode == 0) {
        if (realpath(work, resolved) == NULL) {
            if (out_errno) *out_errno = errno ? errno : ENOENT;
            return -1;
        }
        if (!path_allowed_in_vols(resolved, vols, nvols)) {
            if (out_errno) *out_errno = EACCES;
            return -1;
        }
        snprintf(out, out_sz, "%s", resolved);
        return 0;
    }

    if (mode == 1 && realpath(work, resolved) != NULL) {
        if (!path_allowed_in_vols(resolved, vols, nvols)) {
            if (out_errno) *out_errno = EACCES;
            return -1;
        }
        snprintf(out, out_sz, "%s", resolved);
        return 0;
    }

    /* Trim trailing slashes except root; split parent + leaf cleanly without dereferencing leaf symlink. */
    char clean_w[PATH_MAX];
    snprintf(clean_w, sizeof(clean_w), "%s", work);
    size_t wlen = strlen(clean_w);
    while (wlen > 1 && clean_w[wlen - 1] == '/') clean_w[--wlen] = '\0';
    if (is_any_volume_root(clean_w, vols, nvols)) {
        snprintf(out, out_sz, "%s", clean_w);
        return 0;
    }

    char *sl = strrchr(clean_w, '/');
    if (!sl) return -1;
    char leaf[PATH_MAX];
    snprintf(leaf, sizeof(leaf), "%s", sl + 1);
    if (!leaf[0] || strcmp(leaf, ".") == 0 || strcmp(leaf, "..") == 0 || strchr(leaf, '/') != NULL) {
        if (out_errno) *out_errno = EINVAL;
        return -1;
    }
    if (sl == clean_w) clean_w[1] = '\0';
    else *sl = '\0';

    char parent_real[PATH_MAX];
    if (realpath(clean_w, parent_real) == NULL) {
        if (out_errno) *out_errno = errno ? errno : ENOENT;
        return -1;
    }
    if (!path_allowed_in_vols(parent_real, vols, nvols)) {
        if (out_errno) *out_errno = EACCES;
        return -1;
    }
    if (strlen(parent_real) + 1 + strlen(leaf) >= out_sz) {
        if (out_errno) *out_errno = ENAMETOOLONG;
        return -1;
    }
    snprintf(out, out_sz, "%s/%s", parent_real, leaf);
    if (mode == 2) {
        struct stat lst;
        if (lstat(out, &lst) != 0) {
            if (out_errno) *out_errno = errno ? errno : ENOENT;
            return -1;
        }
    }
    return 0;
}

static int ext_in_list(const char *ext, const char *const *list) {
    for (int i = 0; list[i]; i++) {
        if (strcasecmp(ext, list[i]) == 0) return 1;
    }
    return 0;
}

/* Returns: 0=videos, 1=images, 2=audio, 3=docs, 4=apks, 5=other, 6=archive, 7=pdf, 8=code */
static int classify_file_cat(const char *name) {
    const char *dot = strrchr(name, '.');
    if (!dot || !dot[1]) return 5;
    const char *ext = dot + 1;
    static const char *const vids[] = {"mp4", "mkv", "webm", "mov", "avi", "m4v", "3gp", "flv", "ts", "mpg", "mpeg", NULL};
    static const char *const imgs[] = {"jpg", "jpeg", "png", "webp", "gif", "heic", "heif", "bmp", "dng", "raw", "svg", "avif", NULL};
    static const char *const auds[] = {"mp3", "flac", "m4a", "ogg", "opus", "wav", "aac", "wma", "mid", "aiff", NULL};
    static const char *const arcs[] = {"zip", "rar", "7z", "tar", "gz", "tgz", "bz2", "xz", "zst", NULL};
    static const char *const pdfs[] = {"pdf", NULL};
    static const char *const codes[] = {"json", "xml", "sh", "py", "js", "ts", "html", "css", "c", "cpp", "h", "java", "kt", "conf", "ini", "yaml", "yml", "log", "txt", "md", "sql", "prop", NULL};
    static const char *const docs[] = {"doc", "docx", "xls", "xlsx", "ppt", "pptx", "csv", "rtf", "epub", "odt", NULL};
    static const char *const apks[] = {"apk", "apks", "xapk", "apkm", NULL};
    if (ext_in_list(ext, vids)) return 0;
    if (ext_in_list(ext, imgs)) return 1;
    if (ext_in_list(ext, auds)) return 2;
    if (ext_in_list(ext, apks)) return 4;
    if (ext_in_list(ext, arcs)) return 6;
    if (ext_in_list(ext, pdfs)) return 7;
    if (ext_in_list(ext, codes)) return 8;
    if (ext_in_list(ext, docs)) return 3;
    return 5;
}

typedef struct {
    unsigned long long bytes[9]; /* 0:vid, 1:img, 2:aud, 3:doc, 4:apk, 5:other, 6:arc, 7:pdf, 8:code */
    unsigned long counts[9];
} StorAccum;

#define MAX_DIRSZ_ENTRIES 2048
typedef struct {
    char *path;
    unsigned long long bytes;
} DirSizeEntry;

static DirSizeEntry *g_dirsz_entries = NULL;
static int g_dirsz_count = 0;
static time_t g_dirsz_ts = 0;

static void dirsz_cache_clear(void) {
    pthread_mutex_lock(&g_dirsz_mu);
    if (g_dirsz_entries) {
        for (int i = 0; i < g_dirsz_count; i++) {
            free(g_dirsz_entries[i].path);
        }
        free(g_dirsz_entries);
        g_dirsz_entries = NULL;
    }
    g_dirsz_count = 0;
    g_dirsz_ts = 0;
    pthread_mutex_unlock(&g_dirsz_mu);
}

static int dirsz_lookup(const char *path, time_t now, unsigned long long *out_b) {
    int found = 0;
    pthread_mutex_lock(&g_dirsz_mu);
    if (g_dirsz_entries && now >= g_dirsz_ts && (now - g_dirsz_ts) < 45) {
        for (int i = 0; i < g_dirsz_count; i++) {
            if (g_dirsz_entries[i].path && strcmp(g_dirsz_entries[i].path, path) == 0) {
                *out_b = g_dirsz_entries[i].bytes;
                found = 1;
                break;
            }
        }
    }
    pthread_mutex_unlock(&g_dirsz_mu);
    return found;
}

static void dirsz_insert_one(const char *path, unsigned long long bytes, time_t now) {
    if (!path || !path[0]) return;
    pthread_mutex_lock(&g_dirsz_mu);
    if (!g_dirsz_entries || now < g_dirsz_ts || (now - g_dirsz_ts) >= 45) {
        if (g_dirsz_entries) {
            for (int i = 0; i < g_dirsz_count; i++) free(g_dirsz_entries[i].path);
        } else {
            g_dirsz_entries = calloc(MAX_DIRSZ_ENTRIES, sizeof(DirSizeEntry));
        }
        g_dirsz_count = 0;
        g_dirsz_ts = now;
    }
    if (g_dirsz_entries) {
        for (int i = 0; i < g_dirsz_count; i++) {
            if (g_dirsz_entries[i].path && strcmp(g_dirsz_entries[i].path, path) == 0) {
                g_dirsz_entries[i].bytes = bytes;
                pthread_mutex_unlock(&g_dirsz_mu);
                return;
            }
        }
        if (g_dirsz_count < MAX_DIRSZ_ENTRIES) {
            char *dup = strdup(path);
            if (dup) {
                g_dirsz_entries[g_dirsz_count].path = dup;
                g_dirsz_entries[g_dirsz_count].bytes = bytes;
                g_dirsz_count++;
            }
        }
    }
    pthread_mutex_unlock(&g_dirsz_mu);
}

static int is_android_restricted_sub(const char *dir, const char *root, const char *name) {
    size_t rlen = strlen(root);
    return (strncmp(dir, root, rlen) == 0 &&
            strcmp(dir + rlen, "/Android") == 0 &&
            (strcmp(name, "data") == 0 || strcmp(name, "obb") == 0));
}

static void sanitize_tsv_str(const char *src, char *dst, size_t sz) {
    size_t j = 0;
    for (size_t i = 0; src && src[i] && j + 1 < sz; i++) {
        char c = src[i];
        dst[j++] = (c == '\t' || c == '\n' || c == '\r') ? ' ' : c;
    }
    dst[j] = '\0';
}

static void get_trash_summary(const StorageVol *vols, int nvols, int *out_cnt, unsigned long long *out_bytes) {
    int cnt = 0;
    unsigned long long tot = 0ULL;
    pthread_mutex_lock(&g_trash_mu);
    for (int i = 0; i < nvols; i++) {
        char mf[PATH_MAX];
        snprintf(mf, sizeof(mf), "%s/.flow_trash/.manifest.tsv", vols[i].path);
        FILE *f = fopen(mf, "r");
        if (!f) continue;
        char line[PATH_MAX * 2 + 128];
        while (fgets(line, sizeof(line), f)) {
            char *p1 = strchr(line, '\t');
            char *p2 = p1 ? strchr(p1 + 1, '\t') : NULL;
            char *p3 = p2 ? strchr(p2 + 1, '\t') : NULL;
            char *p4 = p3 ? strchr(p3 + 1, '\t') : NULL;
            char *p5 = p4 ? strchr(p4 + 1, '\t') : NULL;
            char *p6 = p5 ? strchr(p5 + 1, '\t') : NULL;
            if (!p6) continue;
            char *tp = p6 + 1;
            size_t tlen = strlen(tp);
            while (tlen > 0 && (tp[tlen - 1] == '\n' || tp[tlen - 1] == '\r')) tp[--tlen] = '\0';
            struct stat st;
            if (lstat(tp, &st) == 0) {
                cnt++;
                tot += strtoull(p3 + 1, NULL, 10);
            }
        }
        fclose(f);
    }
    pthread_mutex_unlock(&g_trash_mu);
    if (out_cnt) *out_cnt = cnt;
    if (out_bytes) *out_bytes = tot;
}

static unsigned long long walk_stor_breakdown(const char *dir, const char *root, int depth,
                                              StorAccum *acc, DirSizeEntry *ds, int *ds_cnt) {
    if (depth > 14) return 0ULL;
    DIR *d = opendir(dir);
    if (!d) return 0ULL;
    unsigned long long dir_tot = 0ULL;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (depth == 0 && strcmp(de->d_name, ".flow_trash") == 0) continue;
        char full[PATH_MAX];
        if (strlen(dir) + 1 + strlen(de->d_name) >= sizeof(full)) continue;
        snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);

        struct stat st;
        if (lstat(full, &st) != 0) continue;
        if (S_ISLNK(st.st_mode)) continue;
        if (S_ISDIR(st.st_mode)) {
            /* Attribute Android/data & Android/obb cleanly to Apps & System for instant scan speed. */
            if (depth == 1 && is_android_restricted_sub(dir, root, de->d_name)) continue;
            if (strcmp(de->d_name, ".thumbnails") == 0) continue;
            dir_tot += walk_stor_breakdown(full, root, depth + 1, acc, ds, ds_cnt);
        } else if (S_ISREG(st.st_mode)) {
            int cat = classify_file_cat(de->d_name);
            unsigned long long sz = (unsigned long long)st.st_size;
            acc->bytes[cat] += sz;
            acc->counts[cat]++;
            dir_tot += sz;
        }
    }
    closedir(d);
    if (depth >= 1 && depth <= 4 && ds && ds_cnt && *ds_cnt < MAX_DIRSZ_ENTRIES) {
        char *dup = strdup(dir);
        if (dup) {
            ds[*ds_cnt].path = dup;
            ds[*ds_cnt].bytes = dir_tot;
            (*ds_cnt)++;
        }
    }
    return dir_tot;
}

static void handle_api_storage_breakdown(int force, DynBuf *resp) {
    time_t now = time(NULL);
    if (!force) {
        size_t clen = 0;
        char *cached = cache_get_copy(&g_cache_storage, now, &clen);
        if (cached) {
            db_append_n(resp, cached, clen);
            free(cached);
            return;
        }
    }

    StorageVol vols[MAX_STOR_VOLS];
    int nvols = discover_storage_volumes(vols);
    unsigned long long tot_b = vols[0].total_b;
    unsigned long long used_b = vols[0].used_b;
    unsigned long long free_b = vols[0].free_b;
    const char *root = vols[0].path;

    StorAccum acc;
    memset(&acc, 0, sizeof(acc));
    DirSizeEntry *tmp_ds = calloc(MAX_DIRSZ_ENTRIES, sizeof(DirSizeEntry));
    int tmp_cnt = 0;
    walk_stor_breakdown(root, root, 0, &acc, tmp_ds, &tmp_cnt);

    if (tmp_ds) {
        pthread_mutex_lock(&g_dirsz_mu);
        if (g_dirsz_entries) {
            for (int i = 0; i < g_dirsz_count; i++) free(g_dirsz_entries[i].path);
            free(g_dirsz_entries);
        }
        g_dirsz_entries = tmp_ds;
        g_dirsz_count = tmp_cnt;
        g_dirsz_ts = now;
        pthread_mutex_unlock(&g_dirsz_mu);
    }

    int trash_cnt = 0;
    unsigned long long trash_b = 0ULL;
    get_trash_summary(vols, nvols, &trash_cnt, &trash_b);

    unsigned long long docs_non_apk_b = acc.bytes[3] + acc.bytes[6] + acc.bytes[7] + acc.bytes[8];
    unsigned long docs_non_apk_c = acc.counts[3] + acc.counts[6] + acc.counts[7] + acc.counts[8];
    unsigned long long docs_all_b = docs_non_apk_b + acc.bytes[4];
    unsigned long docs_all_c = docs_non_apk_c + acc.counts[4];
    unsigned long long sdcard_media_b = acc.bytes[0] + acc.bytes[1] + acc.bytes[2] +
                                        docs_all_b + acc.bytes[5];
    unsigned long long apps_sys_b = (used_b > sdcard_media_b) ? (used_b - sdcard_media_b) : 0;
    double div_t = (tot_b > 0) ? (double)tot_b : 1.0;

    db_printf(resp,
              "{\"ok\":true,\"ts\":%lld,\"root\":", (long long)now);
    db_append_json_str(resp, root);
    db_printf(resp,
              ",\"total_bytes\":%llu,\"used_bytes\":%llu,\"free_bytes\":%llu,"
              "\"total_gb\":%.1f,\"used_gb\":%.1f,\"free_gb\":%.1f,\"used_pct\":%.1f,"
              "\"trash_count\":%d,\"trash_bytes\":%llu,\"volumes\":[",
              tot_b, used_b, free_b,
              (double)tot_b / 1073741824.0, (double)used_b / 1073741824.0, (double)free_b / 1073741824.0,
              (double)used_b * 100.0 / div_t, trash_cnt, trash_b);
    for (int i = 0; i < nvols; i++) {
        if (i > 0) db_append_n(resp, ",", 1);
        db_append(resp, "{\"id\":");
        db_append_json_str(resp, vols[i].id);
        db_append(resp, ",\"label\":");
        db_append_json_str(resp, vols[i].label);
        db_append(resp, ",\"path\":");
        db_append_json_str(resp, vols[i].path);
        db_printf(resp, ",\"total_bytes\":%llu,\"used_bytes\":%llu,\"free_bytes\":%llu,"
                  "\"total_gb\":%.1f,\"used_gb\":%.1f,\"free_gb\":%.1f,\"used_pct\":%.1f}",
                  vols[i].total_b, vols[i].used_b, vols[i].free_b,
                  (double)vols[i].total_b / 1073741824.0,
                  (double)vols[i].used_b / 1073741824.0,
                  (double)vols[i].free_b / 1073741824.0,
                  vols[i].used_pct);
    }
    db_printf(resp,
              "],\"categories\":["
              "{\"id\":\"apps_sys\",\"bytes\":%llu,\"gb\":%.2f,\"pct\":%.1f,\"count\":0},"
              "{\"id\":\"videos\",\"bytes\":%llu,\"gb\":%.2f,\"pct\":%.1f,\"count\":%lu},"
              "{\"id\":\"images\",\"bytes\":%llu,\"gb\":%.2f,\"pct\":%.1f,\"count\":%lu},"
              "{\"id\":\"audio\",\"bytes\":%llu,\"gb\":%.2f,\"pct\":%.1f,\"count\":%lu},"
              "{\"id\":\"docs\",\"bytes\":%llu,\"gb\":%.2f,\"pct\":%.1f,\"count\":%lu,\"apk_bytes\":%llu,\"apk_count\":%lu,\"arc_bytes\":%llu,\"arc_count\":%lu},"
              "{\"id\":\"other\",\"bytes\":%llu,\"gb\":%.2f,\"pct\":%.1f,\"count\":%lu},"
              "{\"id\":\"free\",\"bytes\":%llu,\"gb\":%.2f,\"pct\":%.1f,\"count\":0}"
              "]}",
              apps_sys_b, (double)apps_sys_b / 1073741824.0, (double)apps_sys_b * 100.0 / div_t,
              acc.bytes[0], (double)acc.bytes[0] / 1073741824.0, (double)acc.bytes[0] * 100.0 / div_t, acc.counts[0],
              acc.bytes[1], (double)acc.bytes[1] / 1073741824.0, (double)acc.bytes[1] * 100.0 / div_t, acc.counts[1],
              acc.bytes[2], (double)acc.bytes[2] / 1073741824.0, (double)acc.bytes[2] * 100.0 / div_t, acc.counts[2],
              docs_all_b, (double)docs_all_b / 1073741824.0, (double)docs_all_b * 100.0 / div_t, docs_all_c, acc.bytes[4], acc.counts[4], acc.bytes[6], acc.counts[6],
              acc.bytes[5], (double)acc.bytes[5] / 1073741824.0, (double)acc.bytes[5] * 100.0 / div_t, acc.counts[5],
              free_b, (double)free_b / 1073741824.0, (double)free_b * 100.0 / div_t);
    cache_put_copy(&g_cache_storage, resp->data, resp->len, now);
}

typedef struct {
    char name[256];
    char *path;
    int is_dir;
    unsigned long long size;
    long long mtime;
    int items;
    const char *cat_str;
} FileItem;

static void free_file_items(FileItem *items, int cnt) {
    if (!items) return;
    for (int i = 0; i < cnt; i++) free(items[i].path);
    free(items);
}

static const char *cat_to_str(int cat, int is_dir) {
    if (is_dir) return "dir";
    switch (cat) {
        case 0: return "video";
        case 1: return "image";
        case 2: return "audio";
        case 3: return "doc";
        case 4: return "apk";
        case 6: return "archive";
        case 7: return "pdf";
        case 8: return "code";
        default: return "other";
    }
}

static int cmp_file_dir_name(const void *a, const void *b) {
    const FileItem *fa = (const FileItem *)a;
    const FileItem *fb = (const FileItem *)b;
    if (fa->is_dir != fb->is_dir) return fb->is_dir - fa->is_dir;
    return strcasecmp(fa->name, fb->name);
}

static int cmp_file_mtime_desc(const void *a, const void *b) {
    const FileItem *fa = (const FileItem *)a;
    const FileItem *fb = (const FileItem *)b;
    if (fb->mtime > fa->mtime) return 1;
    if (fb->mtime < fa->mtime) return -1;
    return strcasecmp(fa->name, fb->name);
}

static int cmp_file_size_desc(const void *a, const void *b) {
    const FileItem *fa = (const FileItem *)a;
    const FileItem *fb = (const FileItem *)b;
    if (fb->size > fa->size) return 1;
    if (fb->size < fa->size) return -1;
    return strcasecmp(fa->name, fb->name);
}

static int count_dir_items_fast(const char *path) {
    DIR *d = opendir(path);
    if (!d) return 0;
    int cnt = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL && cnt < 9999) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        cnt++;
    }
    closedir(d);
    return cnt;
}

static unsigned long long calc_dir_size_bounded(const char *dir, const char *root, int depth,
                                                int *budget, int include_restricted) {
    if (depth > 8 || !budget || *budget <= 0) return 0ULL;
    DIR *d = opendir(dir);
    if (!d) return 0ULL;
    unsigned long long tot = 0ULL;
    struct dirent *de;
    while ((de = readdir(d)) != NULL && *budget > 0) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (strcmp(de->d_name, ".flow_trash") == 0) continue;
        (*budget)--;
        char full[PATH_MAX];
        if (strlen(dir) + 1 + strlen(de->d_name) >= sizeof(full)) continue;
        snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);
        struct stat st;
        if (lstat(full, &st) != 0 || S_ISLNK(st.st_mode)) continue;
        if (S_ISDIR(st.st_mode)) {
            if (!include_restricted && is_android_restricted_sub(dir, root, de->d_name)) continue;
            if (!include_restricted && strcmp(de->d_name, ".thumbnails") == 0) continue;
            tot += calc_dir_size_bounded(full, root, depth + 1, budget, include_restricted);
        } else if (S_ISREG(st.st_mode)) {
            tot += (unsigned long long)st.st_size;
        }
    }
    closedir(d);
    return tot;
}

/* Mode: -3=large, -2=new_files, 0=videos, 1=images, 2=audio, 3=docs(doc+pdf+code+arc+apk), 4=apks, 5=other, 6=archives */
static int match_cat_filter(int want_cat, int file_cat) {
    if (want_cat < 0) return 1;
    if (want_cat == 3) {
        return (file_cat == 3 || file_cat == 4 || file_cat == 6 || file_cat == 7 || file_cat == 8);
    }
    return want_cat == file_cat;
}

static void collect_cat_files(const char *dir, const char *root, int want_cat, int depth,
                              unsigned long long min_sz, long long min_mt, long long max_mt,
                              FileItem *items, int *cnt, int max_n, int *total_found) {
    if (depth > 12) return;
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (de->d_name[0] == '.') continue;
        char full[PATH_MAX];
        if (strlen(dir) + 1 + strlen(de->d_name) >= sizeof(full)) continue;
        snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);
        struct stat st;
        if (lstat(full, &st) != 0 || S_ISLNK(st.st_mode)) continue;
        if (S_ISDIR(st.st_mode)) {
            if (is_android_restricted_sub(dir, root, de->d_name)) continue;
            collect_cat_files(full, root, want_cat, depth + 1, min_sz, min_mt, max_mt, items, cnt, max_n, total_found);
        } else if (S_ISREG(st.st_mode)) {
            unsigned long long fsz = (unsigned long long)st.st_size;
            long long fmt = (long long)st.st_mtime;
            if (want_cat == -3 && fsz < min_sz) continue;
            if (want_cat == -2 && (fmt < min_mt || fmt > max_mt)) continue;
            int fcat = classify_file_cat(de->d_name);
            if (!match_cat_filter(want_cat, fcat)) continue;
            (*total_found)++;
            if (*cnt < max_n) {
                char *pdup = strdup(full);
                if (!pdup) continue;
                FileItem *it = &items[*cnt];
                memset(it, 0, sizeof(*it));
                snprintf(it->name, sizeof(it->name), "%.255s", de->d_name);
                it->path = pdup;
                it->size = fsz;
                it->mtime = fmt;
                it->cat_str = cat_to_str(fcat, 0);
                (*cnt)++;
            }
        }
    }
    closedir(d);
}

    typedef struct {
        char id[64];
        char orig_path[PATH_MAX];
        long long deleted_ts;
        unsigned long long size;
        int is_dir;
        char name[256];
        char trash_path[PATH_MAX];
        const char *cat_str;
    } TrashRow;

static int cmp_trash_row_desc(const void *a, const void *b) {
    const TrashRow *ta = (const TrashRow *)a;
    const TrashRow *tb = (const TrashRow *)b;
    if (tb->deleted_ts > ta->deleted_ts) return 1;
    if (tb->deleted_ts < ta->deleted_ts) return -1;
    return strcmp(tb->id, ta->id);
}

static void handle_api_trash_list(DynBuf *resp) {
    StorageVol vols[MAX_STOR_VOLS];
    int nvols = discover_storage_volumes(vols);

    TrashRow *rows = calloc(512, sizeof(TrashRow));
    if (!rows) {
        db_append(resp, "{\"ok\":false,\"err\":\"oom\"}");
        return;
    }
    int rcnt = 0;
    int total_valid = 0;

    pthread_mutex_lock(&g_trash_mu);
    for (int v = 0; v < nvols; v++) {
        char mf[PATH_MAX];
        snprintf(mf, sizeof(mf), "%s/.flow_trash/.manifest.tsv", vols[v].path);
        FILE *f = fopen(mf, "r");
        if (!f) continue;
        char line[PATH_MAX * 2 + 128];
        while (fgets(line, sizeof(line), f)) {
            size_t ll = strlen(line);
            while (ll > 0 && (line[ll - 1] == '\n' || line[ll - 1] == '\r')) line[--ll] = '\0';
            char *f0 = line;
            char *f1 = strchr(f0, '\t'); if (!f1) continue; *f1++ = '\0';
            char *f2 = strchr(f1, '\t'); if (!f2) continue; *f2++ = '\0';
            char *f3 = strchr(f2, '\t'); if (!f3) continue; *f3++ = '\0';
            char *f4 = strchr(f3, '\t'); if (!f4) continue; *f4++ = '\0';
            char *f5 = strchr(f4, '\t'); if (!f5) continue; *f5++ = '\0';
            char *f6 = strchr(f5, '\t'); if (!f6) continue; *f6++ = '\0';
            struct stat st;
            if (lstat(f6, &st) != 0) continue;
            total_valid++;
            long long dts = atoll(f2);
            int slot = -1;
            if (rcnt < 512) {
                slot = rcnt++;
            } else {
                int min_i = 0;
                for (int k = 1; k < 512; k++) {
                    if (rows[k].deleted_ts < rows[min_i].deleted_ts) min_i = k;
                }
                if (dts >= rows[min_i].deleted_ts) slot = min_i;
            }
            if (slot >= 0) {
                TrashRow *tr = &rows[slot];
                snprintf(tr->id, sizeof(tr->id), "%.63s", f0);
                snprintf(tr->orig_path, sizeof(tr->orig_path), "%s", f1);
                tr->deleted_ts = dts;
                tr->size = strtoull(f3, NULL, 10);
                tr->is_dir = atoi(f4) ? 1 : 0;
                snprintf(tr->name, sizeof(tr->name), "%.255s", f5);
                snprintf(tr->trash_path, sizeof(tr->trash_path), "%s", f6);
                tr->cat_str = cat_to_str(tr->is_dir ? -1 : classify_file_cat(tr->name), tr->is_dir);
            }
        }
        fclose(f);
    }
    pthread_mutex_unlock(&g_trash_mu);

    if (rcnt > 1) qsort(rows, (size_t)rcnt, sizeof(TrashRow), cmp_trash_row_desc);

    db_printf(resp, "{\"ok\":true,\"mode\":\"category\",\"cat\":\"trash\",\"root\":");
    db_append_json_str(resp, vols[0].path);
    db_printf(resp, ",\"total\":%d,\"truncated\":%s,\"count\":%d,\"items\":[",
              total_valid, (total_valid > 512) ? "true" : "false", rcnt);
    for (int i = 0; i < rcnt; i++) {
        TrashRow *tr = &rows[i];
        if (i > 0) db_append_n(resp, ",", 1);
        db_append(resp, "{\"id\":");
        db_append_json_str(resp, tr->id);
        db_append(resp, ",\"name\":");
        db_append_json_str(resp, tr->name);
        db_append(resp, ",\"path\":");
        db_append_json_str(resp, tr->trash_path);
        db_append(resp, ",\"orig_path\":");
        db_append_json_str(resp, tr->orig_path);
        db_printf(resp, ",\"is_dir\":%s,\"size\":%llu,\"mtime\":%lld,\"items\":0,\"cat\":\"%s\"}",
                  tr->is_dir ? "true" : "false", tr->size, tr->deleted_ts, tr->cat_str);
    }
    db_append(resp, "]}");
    free(rows);
}

static void handle_api_files_list(const char *query, DynBuf *resp, int *http_code) {
    char req_path[PATH_MAX] = {0};
    char cat[32] = {0};
    char an_s[8] = {0};
    query_get_param(query, "path", req_path, sizeof(req_path));
    query_get_param(query, "cat", cat, sizeof(cat));
    query_get_param(query, "analyze", an_s, sizeof(an_s));
    int analyze = (strcmp(an_s, "1") == 0);

    if (strcmp(cat, "trash") == 0) {
        handle_api_trash_list(resp);
        return;
    }

    char root[PATH_MAX];
    get_sdcard_root(root);

    int cat_mode = (cat[0] && strcmp(cat, "downloads") != 0);
    int items_cap = cat_mode ? 32768 : 8192;
    FileItem *items = calloc((size_t)items_cap, sizeof(FileItem));
    if (!items) {
        *http_code = 500;
        db_append(resp, "{\"ok\":false,\"err\":\"oom\"}");
        return;
    }
    int cnt = 0;
    time_t now = time(NULL);

    if (cat[0]) {
        int want_cat = -99;
        if (strcmp(cat, "videos") == 0) want_cat = 0;
        else if (strcmp(cat, "images") == 0) want_cat = 1;
        else if (strcmp(cat, "audio") == 0) want_cat = 2;
        else if (strcmp(cat, "docs") == 0) want_cat = 3;
        else if (strcmp(cat, "apks") == 0) want_cat = 4;
        else if (strcmp(cat, "other") == 0) want_cat = 5;
        else if (strcmp(cat, "archives") == 0) want_cat = 6;
        else if (strcmp(cat, "new_files") == 0) want_cat = -2;
        else if (strcmp(cat, "large") == 0) want_cat = -3;

        if (strcmp(cat, "downloads") == 0) {
            snprintf(req_path, sizeof(req_path), "%s/Download", root);
        } else if (want_cat != -99) {
            StorageVol vols[MAX_STOR_VOLS];
            int nvols = discover_storage_volumes(vols);
            int total_found = 0;
            unsigned long long min_sz = (want_cat == -3) ? (10ULL * 1024ULL * 1024ULL) : 0ULL;
            long long min_mt = (want_cat == -2) ? ((long long)now - 7LL * 86400LL) : 0LL;
            long long max_mt = (long long)now + 600LL;
            for (int v = 0; v < nvols; v++) {
                collect_cat_files(vols[v].path, vols[v].path, want_cat, 0,
                                  min_sz, min_mt, max_mt, items, &cnt, items_cap, &total_found);
            }
            if (cnt > 1) {
                qsort(items, (size_t)cnt, sizeof(FileItem),
                      (want_cat == -3) ? cmp_file_size_desc : cmp_file_mtime_desc);
            }
            int cap_n = (want_cat == -2 || want_cat == -3) ? 300 : 1000;
            int emit_n = (cnt > cap_n) ? cap_n : cnt;
            db_append(resp, "{\"ok\":true,\"mode\":\"category\",\"cat\":");
            db_append_json_str(resp, cat);
            db_append(resp, ",\"root\":");
            db_append_json_str(resp, root);
            db_printf(resp, ",\"total\":%d,\"truncated\":%s,\"count\":%d,\"items\":[",
                      total_found, (total_found > emit_n) ? "true" : "false", emit_n);
            for (int i = 0; i < emit_n; i++) {
                if (i > 0) db_append_n(resp, ",", 1);
                db_append(resp, "{\"name\":");
                db_append_json_str(resp, items[i].name);
                db_append(resp, ",\"path\":");
                db_append_json_str(resp, items[i].path);
                db_printf(resp, ",\"is_dir\":false,\"size\":%llu,\"mtime\":%lld,\"items\":0,\"cat\":\"%s\"}",
                          items[i].size, items[i].mtime, items[i].cat_str);
            }
            db_append(resp, "]}");
            free_file_items(items, cnt);
            return;
        }
    }

    char clean_dir[PATH_MAX];
    int path_err = 0;
    if (!req_path[0]) snprintf(req_path, sizeof(req_path), "%s", root);
    if (sanitize_sdcard_path_mode(req_path, clean_dir, sizeof(clean_dir), 0, &path_err) != 0) {
        free_file_items(items, cnt);
        if (strcmp(cat, "downloads") == 0 && path_err == ENOENT) {
            db_append(resp, "{\"ok\":true,\"mode\":\"dir\",\"path\":");
            db_append_json_str(resp, req_path);
            db_append(resp, ",\"root\":");
            db_append_json_str(resp, root);
            db_append(resp, ",\"total\":0,\"truncated\":false,\"count\":0,\"items\":[]}");
            return;
        }
        *http_code = (path_err == ENOENT) ? 404 : 403;
        db_printf(resp, "{\"ok\":false,\"err\":\"%s\"}",
                  (path_err == ENOENT) ? "not_found" : "path_forbidden");
        return;
    }

    char vol_root[PATH_MAX];
    match_volume_root_for_path(clean_dir, vol_root, sizeof(vol_root));

    DIR *d = opendir(clean_dir);
    if (!d) {
        free_file_items(items, cnt);
        *http_code = 404;
        db_append(resp, "{\"ok\":false,\"err\":\"dir_unreadable\"}");
        return;
    }
    int total_found = 0;
    int an_budget = 60000;
    unsigned long long dir_total = 0ULL;
    unsigned long long max_sz = 0ULL;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (strcmp(clean_dir, vol_root) == 0 && strcmp(de->d_name, ".flow_trash") == 0) continue;
        total_found++;
        if (cnt >= items_cap) continue;
        char full[PATH_MAX];
        if (strlen(clean_dir) + 1 + strlen(de->d_name) >= sizeof(full)) continue;
        snprintf(full, sizeof(full), "%s/%s", clean_dir, de->d_name);
        struct stat st;
        if (lstat(full, &st) != 0) continue;
        char *pdup = strdup(full);
        if (!pdup) continue;
        FileItem *it = &items[cnt++];
        memset(it, 0, sizeof(*it));
        snprintf(it->name, sizeof(it->name), "%.255s", de->d_name);
        it->path = pdup;
        it->is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
        it->mtime = (long long)st.st_mtime;
        if (it->is_dir) {
            unsigned long long dsz = 0ULL;
            if (analyze) {
                if (an_budget > 0) dsz = calc_dir_size_bounded(full, vol_root, 0, &an_budget, 1);
            } else if (!dirsz_lookup(full, now, &dsz)) {
                int budget = 2500;
                dsz = calc_dir_size_bounded(full, vol_root, 0, &budget, 0);
                dirsz_insert_one(full, dsz, now);
            }
            it->size = dsz;
            it->items = count_dir_items_fast(full);
        } else {
            it->size = S_ISLNK(st.st_mode) ? 0ULL : (unsigned long long)st.st_size;
            it->items = 0;
        }
        dir_total += it->size;
        if (it->size > max_sz) max_sz = it->size;
        it->cat_str = cat_to_str(it->is_dir ? -1 : classify_file_cat(de->d_name), it->is_dir);
    }
    closedir(d);
    if (cnt > 1) qsort(items, (size_t)cnt, sizeof(FileItem), analyze ? cmp_file_size_desc : cmp_file_dir_name);

    db_append(resp, "{\"ok\":true,\"mode\":\"dir\",\"path\":");
    db_append_json_str(resp, clean_dir);
    db_append(resp, ",\"root\":");
    db_append_json_str(resp, vol_root);
    db_printf(resp, ",\"analyze\":%s,\"max_size\":%llu,\"dir_total\":%llu,\"total\":%d,\"truncated\":%s,\"count\":%d,\"items\":[",
              analyze ? "true" : "false", max_sz, dir_total, total_found, (total_found > cnt) ? "true" : "false", cnt);
    for (int i = 0; i < cnt; i++) {
        if (i > 0) db_append_n(resp, ",", 1);
        db_append(resp, "{\"name\":");
        db_append_json_str(resp, items[i].name);
        db_append(resp, ",\"path\":");
        db_append_json_str(resp, items[i].path);
        db_printf(resp, ",\"is_dir\":%s,\"size\":%llu,\"mtime\":%lld,\"items\":%d,\"cat\":\"%s\"}",
                  items[i].is_dir ? "true" : "false", items[i].size,
                  items[i].mtime, items[i].items, items[i].cat_str);
    }
    db_append(resp, "]}");
    free_file_items(items, cnt);
}

static int is_valid_filename_leaf(const char *s) {
    if (!s || !s[0]) return 0;
    size_t len = strlen(s);
    if (len > 240) return 0;
    if (strcmp(s, ".") == 0 || strcmp(s, "..") == 0) return 0;
    int non_ws = 0;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 0x20 || c == 0x7F) return 0;
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|') return 0;
        if (c != ' ') non_ws = 1;
    }
    return non_ws;
}

static int remove_at_recursive(int parent_fd, const char *name, int depth,
                               unsigned long long *freed_b) {
    if (depth > 32 || parent_fd < 0 || !name || !name[0] ||
        strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return -1;
    }
    struct stat st;
    if (fstatat(parent_fd, name, &st, AT_SYMLINK_NOFOLLOW) != 0) {
        return (errno == ENOENT) ? 0 : -1;
    }
    if (!S_ISDIR(st.st_mode) || S_ISLNK(st.st_mode)) {
        if (unlinkat(parent_fd, name, 0) != 0) {
            return (errno == ENOENT) ? 0 : -1;
        }
        if (freed_b && !S_ISLNK(st.st_mode) && st.st_size > 0) {
            *freed_b += (unsigned long long)st.st_size;
        }
        return 0;
    }
    int dfd = openat(parent_fd, name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dfd < 0) return (errno == ENOENT) ? 0 : -1;
    DIR *d = fdopendir(dfd);
    if (!d) {
        close(dfd);
        return -1;
    }
    int had_err = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (remove_at_recursive(dirfd(d), de->d_name, depth + 1, freed_b) != 0) {
            had_err = 1;
        }
    }
    closedir(d);
    if (unlinkat(parent_fd, name, AT_REMOVEDIR) != 0 && errno != ENOENT) {
        had_err = 1;
    }
    return had_err ? -1 : 0;
}

static int remove_recursive(const char *path, int depth) {
    if (depth > 32) return -1;
    struct stat st;
    if (lstat(path, &st) != 0) return -1;
    if (!S_ISDIR(st.st_mode) || S_ISLNK(st.st_mode)) {
        return unlink(path);
    }
    int dfd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dfd < 0) return -1;
    DIR *d = fdopendir(dfd);
    if (!d) {
        close(dfd);
        return -1;
    }
    int had_err = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (remove_at_recursive(dirfd(d), de->d_name, depth + 1, NULL) != 0) {
            had_err = 1;
        }
    }
    closedir(d);
    if (rmdir(path) != 0 && errno != ENOENT) {
        had_err = 1;
    }
    return had_err ? -1 : 0;
}

static int copy_file_data(const char *src, const char *dst, const struct stat *src_st) {
    int in_fd = open(src, O_RDONLY);
    if (in_fd < 0) return -1;
    mode_t mode = src_st ? (src_st->st_mode & 0777) : 0644;
    if (mode == 0) mode = 0644;
    int out_fd = open(dst, O_WRONLY | O_CREAT | O_EXCL, mode);
    if (out_fd < 0) {
        close(in_fd);
        return -1;
    }
    char buf[32768];
    ssize_t r;
    int err = 0;
    while (1) {
        r = read(in_fd, buf, sizeof(buf));
        if (r < 0) {
            if (errno == EINTR) continue;
            err = -1;
            break;
        }
        if (r == 0) break;
        ssize_t off = 0;
        while (off < r) {
            ssize_t w = write(out_fd, buf + off, (size_t)(r - off));
            if (w < 0) {
                if (errno == EINTR) continue;
                err = -1;
                break;
            }
            if (w == 0) {
                errno = EIO;
                err = -1;
                break;
            }
            off += w;
        }
        if (err) break;
    }
    close(in_fd);
    close(out_fd);
    if (err) {
        int saved_e = errno;
        unlink(dst);
        errno = saved_e;
        return -1;
    }
    if (src_st) {
        struct timespec times[2];
        times[0] = src_st->st_atim;
        times[1] = src_st->st_mtim;
        utimensat(AT_FDCWD, dst, times, 0);
    }
    return 0;
}

static int copy_recursive(const char *src, const char *dst, int depth) {
    if (depth > 32) {
        errno = ELOOP;
        return -1;
    }
    struct stat st;
    if (lstat(src, &st) != 0) return -1;
    if (S_ISLNK(st.st_mode)) {
        char *link_buf = malloc(PATH_MAX);
        if (!link_buf) { errno = ENOMEM; return -1; }
        ssize_t ll = readlink(src, link_buf, PATH_MAX - 1);
        if (ll < 0) {
            int se = errno;
            free(link_buf);
            errno = se;
            return -1;
        }
        link_buf[ll] = '\0';
        int sr = symlink(link_buf, dst);
        int se = errno;
        free(link_buf);
        if (sr != 0 && (se == EPERM || se == EOPNOTSUPP)) return 0;
        errno = se;
        return sr;
    }
    if (S_ISREG(st.st_mode)) {
        return copy_file_data(src, dst, &st);
    }
    if (!S_ISDIR(st.st_mode)) {
        errno = EINVAL;
        return -1;
    }
    int created_dir = 0;
    if (mkdir(dst, 0775) != 0) {
        return -1;
    }
    created_dir = 1;
    DIR *d = opendir(src);
    if (!d) {
        if (created_dir) remove_recursive(dst, 0);
        return -1;
    }
    char *csrc = malloc(PATH_MAX);
    char *cdst = malloc(PATH_MAX);
    if (!csrc || !cdst) {
        free(csrc);
        free(cdst);
        closedir(d);
        errno = ENOMEM;
        if (created_dir) remove_recursive(dst, 0);
        return -1;
    }
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (strlen(src) + 1 + strlen(de->d_name) >= PATH_MAX ||
            strlen(dst) + 1 + strlen(de->d_name) >= PATH_MAX) {
            free(csrc);
            free(cdst);
            closedir(d);
            errno = ENAMETOOLONG;
            if (created_dir) remove_recursive(dst, 0);
            return -1;
        }
        snprintf(csrc, PATH_MAX, "%s/%s", src, de->d_name);
        snprintf(cdst, PATH_MAX, "%s/%s", dst, de->d_name);
        if (copy_recursive(csrc, cdst, depth + 1) != 0) {
            int saved_e = errno;
            free(csrc);
            free(cdst);
            closedir(d);
            if (created_dir) remove_recursive(dst, 0);
            errno = saved_e;
            return -1;
        }
    }
    free(csrc);
    free(cdst);
    closedir(d);
    return 0;
}

static void stat_recursive_info(const char *path, int depth,
                                unsigned long long *total_b,
                                unsigned long *nfiles,
                                unsigned long *ndirs) {
    if (depth > 24) return;
    struct stat st;
    if (lstat(path, &st) != 0 || S_ISLNK(st.st_mode)) return;
    if (!S_ISDIR(st.st_mode)) {
        *total_b += (unsigned long long)st.st_size;
        (*nfiles)++;
        return;
    }
    (*ndirs)++;
    DIR *d = opendir(path);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        char child[PATH_MAX];
        if (strlen(path) + 1 + strlen(de->d_name) >= sizeof(child)) continue;
        snprintf(child, sizeof(child), "%s/%s", path, de->d_name);
        stat_recursive_info(child, depth + 1, total_b, nfiles, ndirs);
    }
    closedir(d);
}

static int make_unique_dest_path(const char *dest_dir, const char *base_name,
                                 char out[PATH_MAX]) {
    if (strlen(dest_dir) + 1 + strlen(base_name) >= PATH_MAX) {
        errno = ENAMETOOLONG;
        return -1;
    }
    snprintf(out, PATH_MAX, "%s/%s", dest_dir, base_name);
    struct stat st;
    if (lstat(out, &st) != 0) return 0;

    char stem[220], ext[64] = {0};
    const char *dot = strrchr(base_name, '.');
    if (dot && dot != base_name && strlen(dot) < sizeof(ext)) {
        size_t slen = (size_t)(dot - base_name);
        if (slen >= sizeof(stem)) slen = sizeof(stem) - 1;
        memcpy(stem, base_name, slen);
        stem[slen] = '\0';
        snprintf(ext, sizeof(ext), "%s", dot);
    } else {
        snprintf(stem, sizeof(stem), "%.219s", base_name);
    }
    for (int n = 1; n <= 99; n++) {
        char cand[PATH_MAX];
        if (snprintf(cand, sizeof(cand), "%s/%s (%d)%s", dest_dir, stem, n, ext) < (int)sizeof(cand) &&
            lstat(cand, &st) != 0) {
            snprintf(out, PATH_MAX, "%s", cand);
            return 0;
        }
    }
    errno = EEXIST;
    return -1;
}

static int ensure_parent_dirs_safe(const char *file_path, const char *vroot) {
    if (!file_path || !file_path[0] || !vroot || !vroot[0]) return -1;
    size_t vlen = strlen(vroot);
    if (strncmp(file_path, vroot, vlen) != 0 || file_path[vlen] != '/' || !file_path[vlen + 1]) return -1;
    if (is_in_flow_trash(file_path)) return -1;
    for (const char *c = file_path; *c; c++) {
        if ((unsigned char)(*c) < 0x20) return -1;
    }

    const char *seg = file_path + vlen + 1;
    while (*seg) {
        const char *ns = strchr(seg, '/');
        size_t slen = ns ? (size_t)(ns - seg) : strlen(seg);
        if (slen == 0 || (slen == 1 && seg[0] == '.') || (slen == 2 && seg[0] == '.' && seg[1] == '.')) {
            return -1;
        }
        if (!ns) break;
        seg = ns + 1;
        if (!*seg) return -1;
    }

    char tmp[PATH_MAX];
    if (strlen(file_path) >= sizeof(tmp)) return -1;
    snprintf(tmp, sizeof(tmp), "%s", file_path);
    char *sl = strrchr(tmp, '/');
    if (!sl || sl <= tmp + vlen) return 0;
    *sl = '\0';

    for (char *p = tmp + vlen + 1; ; p++) {
        if (*p == '/' || *p == '\0') {
            char saved = *p;
            *p = '\0';
            struct stat st;
            if (lstat(tmp, &st) == 0) {
                if (!S_ISDIR(st.st_mode)) return -1;
            } else if (errno == ENOENT) {
                if (mkdir(tmp, 0775) != 0 && errno != EEXIST) return -1;
                if (lstat(tmp, &st) != 0 || !S_ISDIR(st.st_mode)) return -1;
            } else {
                return -1;
            }
            *p = saved;
            if (!saved) break;
        }
    }
    return 0;
}

static void utf8_copy_trunc(char *dst, size_t dst_sz, const char *src, size_t max_bytes) {
    if (!dst || dst_sz == 0) return;
    if (!src) { dst[0] = '\0'; return; }
    size_t cap = dst_sz - 1;
    if (max_bytes < cap) cap = max_bytes;
    size_t len = strlen(src);
    if (len <= cap) {
        memcpy(dst, src, len);
        dst[len] = '\0';
        return;
    }
    size_t cut = cap;
    while (cut > 0 && ((unsigned char)src[cut] & 0xC0) == 0x80) cut--;
    if (cut == 0) cut = cap;
    memcpy(dst, src, cut);
    dst[cut] = '\0';
}

static void trash_remove_manifest_entry_locked(const char *vroot, const char *trash_path) {
    char mf[PATH_MAX], tmp[PATH_MAX];
    snprintf(mf, sizeof(mf), "%s/.flow_trash/.manifest.tsv", vroot);
    snprintf(tmp, sizeof(tmp), "%s/.flow_trash/.manifest.tsv.tmp", vroot);
    FILE *in = fopen(mf, "r");
    if (!in) return;
    FILE *out = fopen(tmp, "w");
    if (!out) { fclose(in); return; }
    char line[PATH_MAX * 2 + 128];
    while (fgets(line, sizeof(line), in)) {
        char copy[PATH_MAX * 2 + 128];
        snprintf(copy, sizeof(copy), "%s", line);
        size_t ll = strlen(copy);
        while (ll > 0 && (copy[ll - 1] == '\n' || copy[ll - 1] == '\r')) copy[--ll] = '\0';
        char *last_tab = strrchr(copy, '\t');
        if (last_tab && strcmp(last_tab + 1, trash_path) == 0) continue;
        fputs(line, out);
    }
    fclose(in);
    fclose(out);
    chmod(tmp, 0644);
    rename(tmp, mf);
}

static void sanitize_fname_safe(char *s) {
    for (char *p = s; p && *p; p++) {
        if (*p == '\t' || *p == '\r' || *p == '\n' || *p == '/') *p = '_';
    }
}

static int trash_move_item(const char *cp) {
    struct stat st;
    if (lstat(cp, &st) != 0) return -1;
    int is_dir = S_ISDIR(st.st_mode) ? 1 : 0;
    unsigned long long sz = 0ULL;
    if (is_dir) {
        unsigned long nf = 0, nd = 0;
        stat_recursive_info(cp, 0, &sz, &nf, &nd);
    } else if (!S_ISLNK(st.st_mode)) {
        sz = (unsigned long long)st.st_size;
    }

    char vroot[PATH_MAX];
    match_volume_root_for_path(cp, vroot, sizeof(vroot));
    char tdir[PATH_MAX];
    snprintf(tdir, sizeof(tdir), "%s/.flow_trash", vroot);

    const char *base = strrchr(cp, '/');
    base = base ? (base + 1) : cp;

    time_t now = time(NULL);
    pthread_mutex_lock(&g_trash_mu);
    ensure_dir(tdir, 0775);
    g_trash_seq++;
    unsigned long seq = g_trash_seq;

    char tid[64], base180[192], base170[192];
    snprintf(tid, sizeof(tid), "%lld_%lu", (long long)now, seq);
    utf8_copy_trunc(base180, sizeof(base180), base, 180);
    utf8_copy_trunc(base170, sizeof(base170), base, 170);
    sanitize_fname_safe(base180);
    sanitize_fname_safe(base170);
    char dst[PATH_MAX];
    snprintf(dst, sizeof(dst), "%s/%s_%s", tdir, tid, base180);
    if (lstat(dst, &st) == 0) {
        snprintf(dst, sizeof(dst), "%s/%s_%lu_%s", tdir, tid, seq + 7, base170);
    }

    int moved = 0;
    if (rename(cp, dst) == 0) {
        moved = 1;
    } else if (copy_recursive(cp, dst, 0) == 0) {
        if (remove_recursive(cp, 0) == 0) {
            moved = 1;
        }
        /* Keep copied dst intact rather than deleting either copy on partial unlink. */
    }
    if (moved) {
        char s_orig[PATH_MAX], s_name[256], mf[PATH_MAX];
        sanitize_tsv_str(cp, s_orig, sizeof(s_orig));
        sanitize_tsv_str(base, s_name, sizeof(s_name));
        snprintf(mf, sizeof(mf), "%s/.manifest.tsv", tdir);
        FILE *f = fopen(mf, "a");
        if (f) {
            fprintf(f, "%s\t%s\t%lld\t%llu\t%d\t%s\t%s\n",
                    tid, s_orig, (long long)now, sz, is_dir, s_name, dst);
            fclose(f);
            chmod(mf, 0644);
        }
    }
    pthread_mutex_unlock(&g_trash_mu);
    return moved ? 0 : -1;
}

static int trash_restore_item(const char *trash_path) {
    char vroot[PATH_MAX];
    match_volume_root_for_path(trash_path, vroot, sizeof(vroot));
    pthread_mutex_lock(&g_trash_mu);
    char mf[PATH_MAX];
    snprintf(mf, sizeof(mf), "%s/.flow_trash/.manifest.tsv", vroot);
    FILE *f = fopen(mf, "r");
    char orig_path[PATH_MAX] = {0};
    char base_name[256] = {0};
    if (f) {
        char line[PATH_MAX * 2 + 128];
        while (fgets(line, sizeof(line), f)) {
            size_t ll = strlen(line);
            while (ll > 0 && (line[ll - 1] == '\n' || line[ll - 1] == '\r')) line[--ll] = '\0';
            char *f0 = line;
            char *f1 = strchr(f0, '\t'); if (!f1) continue; *f1++ = '\0';
            char *f2 = strchr(f1, '\t'); if (!f2) continue; *f2++ = '\0';
            char *f3 = strchr(f2, '\t'); if (!f3) continue; *f3++ = '\0';
            char *f4 = strchr(f3, '\t'); if (!f4) continue; *f4++ = '\0';
            char *f5 = strchr(f4, '\t'); if (!f5) continue; *f5++ = '\0';
            char *f6 = strchr(f5, '\t'); if (!f6) continue; *f6++ = '\0';
            if (strcmp(f6, trash_path) == 0) {
                snprintf(orig_path, sizeof(orig_path), "%s", f1);
                snprintf(base_name, sizeof(base_name), "%.255s", f5);
                break;
            }
        }
        fclose(f);
    }
    if (!orig_path[0] ||
        strchr(base_name, '/') != NULL ||
        strcmp(base_name, ".") == 0 ||
        strcmp(base_name, "..") == 0 ||
        ensure_parent_dirs_safe(orig_path, vroot) != 0) {
        pthread_mutex_unlock(&g_trash_mu);
        return -1;
    }
    char dst[PATH_MAX];
    snprintf(dst, sizeof(dst), "%s", orig_path);
    struct stat st;
    if (lstat(dst, &st) == 0) {
        char pdir[PATH_MAX];
        snprintf(pdir, sizeof(pdir), "%s", orig_path);
        char *sl = strrchr(pdir, '/');
        if (sl && sl != pdir) {
            *sl = '\0';
            if (make_unique_dest_path(pdir, base_name[0] ? base_name : (sl + 1), dst) != 0) {
                pthread_mutex_unlock(&g_trash_mu);
                return -1;
            }
        } else {
            pthread_mutex_unlock(&g_trash_mu);
            return -1;
        }
    }
    if (lstat(dst, &st) == 0 && S_ISLNK(st.st_mode)) {
        pthread_mutex_unlock(&g_trash_mu);
        return -1;
    }
    int ok = 0;
    if (rename(trash_path, dst) == 0) {
        ok = 1;
    } else if (copy_recursive(trash_path, dst, 0) == 0 && remove_recursive(trash_path, 0) == 0) {
        ok = 1;
    }
    if (ok) trash_remove_manifest_entry_locked(vroot, trash_path);
    pthread_mutex_unlock(&g_trash_mu);
    return ok ? 0 : -1;
}

static void handle_api_files_op(const char *body, DynBuf *resp, int *http_code) {
    char op[32], dest[PATH_MAX], name[256];
    if (json_get_str(body, "op", op, sizeof(op)) != 0) {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"missing_op\"}");
        return;
    }

    StorageVol vols[MAX_STOR_VOLS];
    int nvols = discover_storage_volumes(vols);

    if (strcmp(op, "empty_trash") == 0) {
        if (!g_test_ipc_mode) {
            pthread_mutex_lock(&g_trash_mu);
            for (int v = 0; v < nvols; v++) {
                char tdir[PATH_MAX];
                snprintf(tdir, sizeof(tdir), "%s/.flow_trash", vols[v].path);
                struct stat st;
                if (lstat(tdir, &st) == 0) remove_recursive(tdir, 0);
            }
            pthread_mutex_unlock(&g_trash_mu);
        }
        ipc_invalidate_caches("storage");
        db_append(resp, "{\"ok\":true,\"op\":\"empty_trash\"}");
        return;
    }

    if (strcmp(op, "mkdir") == 0) {
        if (json_get_str(body, "dest", dest, sizeof(dest)) != 0 ||
            json_get_str(body, "name", name, sizeof(name)) != 0 ||
            !is_valid_filename_leaf(name)) {
            *http_code = 400;
            db_append(resp, "{\"ok\":false,\"err\":\"invalid_mkdir_args\"}");
            return;
        }
        char cdir[PATH_MAX], full[PATH_MAX];
        int perr = 0;
        if (sanitize_sdcard_path_mode(dest, cdir, sizeof(cdir), 0, &perr) != 0) {
            *http_code = (perr == ENOENT) ? 404 : 403;
            db_printf(resp, "{\"ok\":false,\"err\":\"%s\"}", (perr == ENOENT) ? "not_found" : "path_forbidden");
            return;
        }
        if (strlen(cdir) + 1 + strlen(name) >= sizeof(full)) {
            *http_code = 400;
            db_append(resp, "{\"ok\":false,\"err\":\"path_too_long\"}");
            return;
        }
        snprintf(full, sizeof(full), "%s/%s", cdir, name);
        if (!g_test_ipc_mode && mkdir(full, 0775) != 0) {
            int me = errno;
            *http_code = (me == EEXIST) ? 409 : 400;
            db_printf(resp, "{\"ok\":false,\"err\":\"%s\"}",
                      (me == EEXIST) ? "target_exists" : "mkdir_failed");
            return;
        }
        ipc_invalidate_caches("storage");
        db_append(resp, "{\"ok\":true,\"op\":\"mkdir\",\"path\":");
        db_append_json_str(resp, full);
        db_append(resp, "}");
        return;
    }

    char (*paths)[PATH_MAX] = calloc(1024, sizeof(char[PATH_MAX]));
    if (!paths) {
        *http_code = 500;
        db_append(resp, "{\"ok\":false,\"err\":\"oom\"}");
        return;
    }
    int pcnt = json_get_str_array(body, "paths", paths, 1024);
    if (pcnt <= 0) {
        free(paths);
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"missing_paths\"}");
        return;
    }

    if (strcmp(op, "install_apk") == 0) {
        char cp[PATH_MAX];
        int perr = 0;
        if (sanitize_sdcard_path_mode(paths[0], cp, sizeof(cp), 0, &perr) != 0) {
            free(paths);
            *http_code = (perr == ENOENT) ? 404 : 403;
            db_append(resp, "{\"ok\":false,\"err\":\"path_forbidden\"}");
            return;
        }
        size_t clen = strlen(cp);
        free(paths);
        if (clen < 5 || strcasecmp(cp + clen - 4, ".apk") != 0) {
            *http_code = 400;
            db_append(resp, "{\"ok\":false,\"err\":\"not_apk\"}");
            return;
        }
        if (g_test_ipc_mode) {
            db_append(resp, "{\"ok\":true,\"op\":\"install_apk\",\"dry_run\":true}");
            return;
        }
        pthread_mutex_lock(&g_ctl_mu);
        char *argv[] = {"sh", CTL_BIN_PATH, "install_apk", cp, NULL};
        int rc = run_exec_capture_timeout("/system/bin/sh", argv, resp, 90);
        pthread_mutex_unlock(&g_ctl_mu);
        if (rc == -2) {
            resp->len = 0;
            if (resp->data) resp->data[0] = '\0';
            *http_code = 504;
            db_append(resp, "{\"ok\":false,\"err\":\"timeout\"}");
        } else if (resp->len == 0) {
            db_printf(resp, "{\"ok\":%s,\"rc\":%d}", (rc == 0) ? "true" : "false", rc);
        }
        ipc_invalidate_caches("apps");
        ipc_invalidate_caches("storage");
        return;
    }

    if (strcmp(op, "info") == 0) {
        unsigned long long total_b = 0;
        unsigned long nfiles = 0, ndirs = 0;
        long long latest_mt = 0;
        char first_clean[PATH_MAX] = {0};
        for (int i = 0; i < pcnt; i++) {
            char cp[PATH_MAX];
            int perr = 0;
            if (sanitize_sdcard_path_mode(paths[i], cp, sizeof(cp), 2, &perr) != 0) {
                free(paths);
                *http_code = (perr == ENOENT) ? 404 : 403;
                db_printf(resp, "{\"ok\":false,\"err\":\"%s\"}",
                          (perr == ENOENT) ? "not_found" : "path_forbidden");
                return;
            }
            if (i == 0) snprintf(first_clean, sizeof(first_clean), "%s", cp);
            struct stat st;
            if (lstat(cp, &st) == 0 && (long long)st.st_mtime > latest_mt) {
                latest_mt = (long long)st.st_mtime;
            }
            stat_recursive_info(cp, 0, &total_b, &nfiles, &ndirs);
        }
        free(paths);
        db_append(resp, "{\"ok\":true,\"op\":\"info\",\"path\":");
        db_append_json_str(resp, first_clean);
        db_printf(resp,
                  ",\"items\":%d,\"size\":%llu,\"files\":%lu,\"dirs\":%lu,\"mtime\":%lld}",
                  pcnt, total_b, nfiles, ndirs, latest_mt);
        return;
    }

    if (strcmp(op, "rename") == 0) {
        if (json_get_str(body, "name", name, sizeof(name)) != 0 ||
            !is_valid_filename_leaf(name)) {
            free(paths);
            *http_code = 400;
            db_append(resp, "{\"ok\":false,\"err\":\"invalid_name\"}");
            return;
        }
        char src_c[PATH_MAX];
        int perr = 0;
        if (sanitize_sdcard_path_mode(paths[0], src_c, sizeof(src_c), 2, &perr) != 0 ||
            is_any_volume_root(src_c, vols, nvols)) {
            free(paths);
            *http_code = (perr == ENOENT) ? 404 : 403;
            db_printf(resp, "{\"ok\":false,\"err\":\"%s\"}",
                      (perr == ENOENT) ? "not_found" : "path_forbidden");
            return;
        }
        const char *old_leaf = strrchr(src_c, '/');
        old_leaf = old_leaf ? (old_leaf + 1) : src_c;
        if (strcmp(old_leaf, name) == 0) {
            free(paths);
            db_append(resp, "{\"ok\":true,\"op\":\"rename\",\"path\":");
            db_append_json_str(resp, src_c);
            db_append(resp, "}");
            return;
        }

        char dst_c[PATH_MAX];
        snprintf(dst_c, sizeof(dst_c), "%s", src_c);
        char *sl = strrchr(dst_c, '/');
        if (!sl || (size_t)(sl - dst_c) + 1 + strlen(name) >= sizeof(dst_c)) {
            free(paths);
            *http_code = 400;
            db_append(resp, "{\"ok\":false,\"err\":\"invalid_dest\"}");
            return;
        }
        strcpy(sl + 1, name);

        int is_case_only = (strcasecmp(old_leaf, name) == 0);
        struct stat est;
        if (!is_case_only && lstat(dst_c, &est) == 0) {
            free(paths);
            *http_code = 409;
            db_append(resp, "{\"ok\":false,\"err\":\"target_exists\"}");
            return;
        }
        int rc = 0;
        if (!g_test_ipc_mode) {
            if (is_case_only) {
                char tmp_c[PATH_MAX];
                if (strlen(src_c) + 28 < sizeof(tmp_c)) {
                    snprintf(tmp_c, sizeof(tmp_c), "%s.flow_rn_%d_%lld", src_c, (int)getpid(), (long long)time(NULL));
                    if (rename(src_c, tmp_c) == 0) {
                        rc = rename(tmp_c, dst_c);
                        if (rc != 0) rename(tmp_c, src_c);
                    } else {
                        rc = -1;
                    }
                } else {
                    rc = rename(src_c, dst_c);
                }
            } else {
                rc = rename(src_c, dst_c);
            }
        }
        free(paths);
        if (rc != 0) {
            *http_code = 400;
            db_append(resp, "{\"ok\":false,\"err\":\"rename_failed\"}");
            return;
        }
        ipc_invalidate_caches("storage");
        db_append(resp, "{\"ok\":true,\"op\":\"rename\",\"path\":");
        db_append_json_str(resp, dst_c);
        db_append(resp, "}");
        return;
    }

    if (strcmp(op, "restore") == 0) {
        int done = 0, fail = 0;
        for (int i = 0; i < pcnt; i++) {
            char cp[PATH_MAX];
            if (sanitize_sdcard_path_mode(paths[i], cp, sizeof(cp), 2, NULL) != 0 ||
                !is_in_flow_trash(cp)) {
                fail++;
                continue;
            }
            if (g_test_ipc_mode || trash_restore_item(cp) == 0) done++;
            else fail++;
        }
        free(paths);
        ipc_invalidate_caches("storage");
        if (done == 0 && fail > 0) *http_code = 400;
        db_printf(resp, "{\"ok\":%s,\"op\":\"restore\",\"restored\":%d,\"failed\":%d}",
                  (fail == 0) ? "true" : "false", done, fail);
        return;
    }

    if (strcmp(op, "delete") == 0) {
        int permanent = json_get_bool_int(body, "permanent", 0);
        int use_trash = (!permanent && g_cfg_recycle_bin);
        int done = 0, fail = 0, trashed = 0;
        for (int i = 0; i < pcnt; i++) {
            char cp[PATH_MAX];
            if (sanitize_sdcard_path_mode(paths[i], cp, sizeof(cp), 2, NULL) != 0 ||
                is_any_volume_root(cp, vols, nvols)) {
                fail++;
                continue;
            }
            if (g_test_ipc_mode) {
                done++;
                if (use_trash && !is_in_flow_trash(cp)) trashed++;
                continue;
            }
            if (use_trash && !is_in_flow_trash(cp)) {
                if (trash_move_item(cp) == 0) { done++; trashed++; }
                else fail++;
            } else {
                if (remove_recursive(cp, 0) == 0) {
                    if (is_in_flow_trash(cp)) {
                        char vr[PATH_MAX];
                        match_volume_root_for_path(cp, vr, sizeof(vr));
                        pthread_mutex_lock(&g_trash_mu);
                        trash_remove_manifest_entry_locked(vr, cp);
                        pthread_mutex_unlock(&g_trash_mu);
                    }
                    done++;
                } else {
                    fail++;
                }
            }
        }
        free(paths);
        ipc_invalidate_caches("storage");
        if (done == 0 && fail > 0) *http_code = 400;
        db_printf(resp, "{\"ok\":%s,\"op\":\"delete\",\"deleted\":%d,\"trashed\":%d,\"failed\":%d}",
                  (fail == 0) ? "true" : "false", done, trashed, fail);
        return;
    }

    if (strcmp(op, "copy") == 0 || strcmp(op, "move") == 0) {
        char ddir[PATH_MAX];
        if (json_get_str(body, "dest", dest, sizeof(dest)) != 0 ||
            sanitize_sdcard_path_mode(dest, ddir, sizeof(ddir), 0, NULL) != 0) {
            free(paths);
            *http_code = 403;
            db_append(resp, "{\"ok\":false,\"err\":\"dest_forbidden\"}");
            return;
        }
        int done = 0, fail = 0;
        int is_move = (strcmp(op, "move") == 0);
        for (int i = 0; i < pcnt; i++) {
            char cp[PATH_MAX];
            if (sanitize_sdcard_path_mode(paths[i], cp, sizeof(cp), 2, NULL) != 0 ||
                is_any_volume_root(cp, vols, nvols)) {
                fail++;
                continue;
            }
            size_t clen = strlen(cp);
            if (strcmp(ddir, cp) == 0 ||
                (strncmp(ddir, cp, clen) == 0 && ddir[clen] == '/')) {
                fail++;
                continue;
            }
            const char *base = strrchr(cp, '/');
            size_t parent_len = base ? (size_t)(base - cp) : 0;
            base = base ? (base + 1) : cp;

            /* Moving an item into its own parent folder is a clean no-op instead of duplicating as "(1)". */
            if (is_move && strlen(ddir) == parent_len && strncmp(cp, ddir, parent_len) == 0) {
                done++;
                continue;
            }

            char target[PATH_MAX];
            if (make_unique_dest_path(ddir, base, target) != 0) {
                fail++;
                continue;
            }
            if (g_test_ipc_mode) {
                done++;
                continue;
            }
            if (is_move) {
                if (rename(cp, target) == 0) {
                    done++;
                } else if (copy_recursive(cp, target, 0) == 0) {
                    if (remove_recursive(cp, 0) == 0) {
                        done++;
                    } else {
                        fail++;
                    }
                } else {
                    fail++;
                }
            } else {
                if (copy_recursive(cp, target, 0) == 0) done++;
                else fail++;
            }
        }
        free(paths);
        ipc_invalidate_caches("storage");
        if (done == 0 && fail > 0) *http_code = 400;
        db_printf(resp, "{\"ok\":%s,\"op\":\"%s\",\"processed\":%d,\"failed\":%d}",
                  (fail == 0) ? "true" : "false", op, done, fail);
        return;
    }

    free(paths);
    *http_code = 400;
    db_append(resp, "{\"ok\":false,\"err\":\"unknown_file_op\"}");
}

/* ---- Native Fast Hibernator (/api/hib/state, /api/hib/now, screen-off auto-trigger) ---- */
static int is_pid_cgroup_frozen(uid_t uid, int pid) {
    return is_cgroup_frozen(uid, pid);
}

typedef struct {
    char pkg[MAX_PKG_LEN];
    int pid_count;
    int all_frozen;
} RunningPkgFreeze;

static int load_hib_targets(char (*targets)[MAX_PKG_LEN], int max_n) {
    int tcnt = 0;
    FILE *hf = fopen(HIBLIST_PATH, "r");
    if (!hf || !targets) return 0;
    char line[256];
    while (fgets(line, sizeof(line), hf) && tcnt < max_n) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == '\n' || *p == '\0') continue;
        char *hash = strchr(p, '#');
        if (hash) *hash = '\0';
        char *end = p + strlen(p);
        while (end > p && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t')) {
            *--end = '\0';
        }
        if (is_valid_pkg_name(p)) snprintf(targets[tcnt++], MAX_PKG_LEN, "%s", p);
    }
    fclose(hf);
    return tcnt;
}

static void scan_running_user_pkgs_freeze(RunningPkgFreeze *out, int *cnt, int max_n,
                                          int check_freeze,
                                          const char (*filter_targets)[MAX_PKG_LEN],
                                          int filter_cnt) {
    *cnt = 0;
    DIR *pd = opendir("/proc");
    if (!pd) return;
    struct dirent *de;
    while ((de = readdir(pd)) != NULL) {
        const char *dn = de->d_name;
        if (!isdigit((unsigned char)dn[0])) continue;
        int all_dig = 1;
        for (const char *q = dn; *q; q++) {
            if (!isdigit((unsigned char)*q)) { all_dig = 0; break; }
        }
        if (!all_dig) continue;
        int pid = atoi(dn);
        if (pid <= 1) continue;

        char path[96], stline[64], cmd[160];
        snprintf(path, sizeof(path), "/proc/%s/status", dn);
        FILE *sf = fopen(path, "r");
        if (!sf) continue;
        char state_ch = '\0';
        long uid_v = -1;
        int got_state = 0, got_uid = 0;
        while (fgets(stline, sizeof(stline), sf)) {
            if (!got_state && strncmp(stline, "State:", 6) == 0) {
                const char *sp = stline + 6;
                while (*sp == ' ' || *sp == '\t') sp++;
                state_ch = *sp;
                got_state = 1;
            } else if (!got_uid && strncmp(stline, "Uid:", 4) == 0) {
                uid_v = atol(stline + 4);
                got_uid = 1;
            }
            if (got_state && got_uid) break;
        }
        fclose(sf);
        if (state_ch == 'Z' || state_ch == 'X' || uid_v < 10000) continue;

        snprintf(path, sizeof(path), "/proc/%s/cmdline", dn);
        int fd = open(path, O_RDONLY);
        if (fd < 0) continue;
        ssize_t n = read(fd, cmd, sizeof(cmd) - 1);
        close(fd);
        if (n <= 0) continue;
        cmd[n] = '\0';
        char *col = strchr(cmd, ':');
        if (col) *col = '\0';
        if (!is_valid_pkg_name(cmd)) continue;

        if (filter_targets && filter_cnt > 0) {
            int match = 0;
            for (int t = 0; t < filter_cnt; t++) {
                if (strcmp(filter_targets[t], cmd) == 0) { match = 1; break; }
            }
            if (!match) continue;
        }

        int idx = -1;
        for (int i = 0; i < *cnt; i++) {
            if (strcmp(out[i].pkg, cmd) == 0) { idx = i; break; }
        }
        if (idx < 0) {
            if (*cnt >= max_n) continue;
            idx = (*cnt)++;
            snprintf(out[idx].pkg, MAX_PKG_LEN, "%s", cmd);
            out[idx].pid_count = 0;
            out[idx].all_frozen = 1;
        }
        out[idx].pid_count++;
        if (check_freeze && out[idx].all_frozen) {
            if (!is_pid_cgroup_frozen((uid_t)uid_v, pid)) {
                out[idx].all_frozen = 0;
            }
        }
    }
    closedir(pd);
}

static void scan_running_user_pkgs(char out[][MAX_PKG_LEN], int *cnt, int max_n) {
    *cnt = 0;
    RunningPkgFreeze *tmp = calloc((size_t)max_n, sizeof(RunningPkgFreeze));
    if (!tmp) return;
    int rcnt = 0;
    scan_running_user_pkgs_freeze(tmp, &rcnt, max_n, 0, NULL, 0);
    for (int i = 0; i < rcnt && i < max_n; i++) {
        snprintf(out[i], MAX_PKG_LEN, "%s", tmp[i].pkg);
    }
    *cnt = rcnt;
    free(tmp);
}

static int has_unfrozen_hib_target(void) {
    char (*targets)[MAX_PKG_LEN] = calloc(256, MAX_PKG_LEN);
    if (!targets) return 1;
    int raw_cnt = load_hib_targets(targets, 256);
    int tcnt = 0;
    for (int i = 0; i < raw_cnt; i++) {
        if (!is_protected_pkg(targets[i], g_hw_ptr)) {
            if (tcnt != i) snprintf(targets[tcnt], MAX_PKG_LEN, "%s", targets[i]);
            tcnt++;
        }
    }
    if (tcnt == 0) {
        free(targets);
        return 0;
    }

    int found_unfrozen = 0;
    DIR *pd = opendir("/proc");
    if (pd) {
        struct dirent *de;
        while ((de = readdir(pd)) != NULL) {
            const char *dn = de->d_name;
            if (!isdigit((unsigned char)dn[0])) continue;
            int all_dig = 1;
            for (const char *q = dn; *q; q++) {
                if (!isdigit((unsigned char)*q)) { all_dig = 0; break; }
            }
            if (!all_dig) continue;
            int pid = atoi(dn);
            if (pid <= 1) continue;

            char path[96], stline[64], cmd[160];
            snprintf(path, sizeof(path), "/proc/%s/status", dn);
            FILE *sf = fopen(path, "r");
            if (!sf) continue;
            char state_ch = '\0';
            long uid_v = -1;
            int got_state = 0, got_uid = 0;
            while (fgets(stline, sizeof(stline), sf)) {
                if (!got_state && strncmp(stline, "State:", 6) == 0) {
                    const char *sp = stline + 6;
                    while (*sp == ' ' || *sp == '\t') sp++;
                    state_ch = *sp;
                    got_state = 1;
                } else if (!got_uid && strncmp(stline, "Uid:", 4) == 0) {
                    uid_v = atol(stline + 4);
                    got_uid = 1;
                }
                if (got_state && got_uid) break;
            }
            fclose(sf);
            if (state_ch == 'Z' || state_ch == 'X' || uid_v < 10000) continue;

            snprintf(path, sizeof(path), "/proc/%s/cmdline", dn);
            int fd = open(path, O_RDONLY);
            if (fd < 0) continue;
            ssize_t n = read(fd, cmd, sizeof(cmd) - 1);
            close(fd);
            if (n <= 0) continue;
            cmd[n] = '\0';
            char *col = strchr(cmd, ':');
            if (col) *col = '\0';
            if (!is_valid_pkg_name(cmd)) continue;

            int match = 0;
            for (int i = 0; i < tcnt; i++) {
                if (strcmp(targets[i], cmd) == 0) { match = 1; break; }
            }
            if (!match) continue;

            if (!is_pid_cgroup_frozen((uid_t)uid_v, pid)) {
                found_unfrozen = 1;
                break;
            }
        }
        closedir(pd);
    }
    free(targets);
    return found_unfrozen;
}

static void handle_api_hib_state(int force, DynBuf *resp) {
    char (*apps)[MAX_PKG_LEN] = calloc(256, MAX_PKG_LEN);
    char (*running)[MAX_PKG_LEN] = calloc(256, MAX_PKG_LEN);
    int app_cnt = 0, run_cnt = 0;

    FILE *hf = fopen(HIBLIST_PATH, "r");
    if (hf && apps) {
        char line[256];
        while (fgets(line, sizeof(line), hf) && app_cnt < 256) {
            char *p = line;
            while (*p == ' ' || *p == '\t') p++;
            if (*p == '#' || *p == '\n' || *p == '\0') continue;
            char *hash = strchr(p, '#');
            if (hash) *hash = '\0';
            char *end = p + strlen(p);
            while (end > p && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ' || end[-1] == '\t')) {
                *--end = '\0';
            }
            if (p[0]) snprintf(apps[app_cnt++], MAX_PKG_LEN, "%.*s", MAX_PKG_LEN - 1, p);
        }
    }
    if (hf) fclose(hf);

    if (running) scan_running_user_pkgs(running, &run_cnt, 256);

    /* Disabled/frozen list cached for 15s so switching to System tab never stalls on pm. */
    time_t now = time(NULL);
    size_t flen = 0;
    char *frz_json = force ? NULL : cache_get_copy(&g_cache_disabled_pkgs, now, &flen);
    if (!frz_json) {
        DynBuf pm_out, jbuf;
        db_init(&pm_out, 1024);
        db_init(&jbuf, 1024);
        char *argv[] = {"pm", "list", "packages", "-3", "-d", NULL};
        run_exec_capture("/system/bin/pm", argv, &pm_out);
        db_append_n(&jbuf, "[", 1);
        int first = 1;
        char *sv = NULL;
        for (char *tok = strtok_r(pm_out.data ? pm_out.data : "", "\r\n", &sv);
             tok; tok = strtok_r(NULL, "\r\n", &sv)) {
            if (strncmp(tok, "package:", 8) == 0) tok += 8;
            if (!is_valid_pkg_name(tok)) continue;
            if (!first) db_append_n(&jbuf, ",", 1);
            first = 0;
            db_append_json_str(&jbuf, tok);
        }
        db_append_n(&jbuf, "]", 1);
        cache_put_copy(&g_cache_disabled_pkgs, jbuf.data, jbuf.len, now);
        frz_json = jbuf.data; /* caller frees */
        db_free(&pm_out);
    }

    long long l_ts = 0;
    int l_cnt = 0;
    char l_mode[32] = "deep";
    char lraw[128] = {0};
    if (read_file_str(HIB_LAST_PATH, lraw, sizeof(lraw)) == 0 && lraw[0]) {
        char *p1 = strchr(lraw, '|');
        char *p2 = p1 ? strchr(p1 + 1, '|') : NULL;
        char *p3 = p2 ? strchr(p2 + 1, '|') : NULL;
        if (p1) *p1 = '\0';
        if (p2) *p2 = '\0';
        if (p3) *p3 = '\0';
        l_ts = atoll(lraw);
        if (p1) l_cnt = atoi(p1 + 1);
        if (p2 && p2[1]) snprintf(l_mode, sizeof(l_mode), "%.31s", p2 + 1);
    }

    db_append(resp, "{\"ok\":true,\"apps\":[");
    for (int i = 0; i < app_cnt; i++) {
        if (i > 0) db_append_n(resp, ",", 1);
        db_append_json_str(resp, apps[i]);
    }
    db_printf(resp, "],\"frozen\":%s,\"running\":[", frz_json ? frz_json : "[]");
    for (int i = 0; i < run_cnt; i++) {
        if (i > 0) db_append_n(resp, ",", 1);
        db_append_json_str(resp, running[i]);
    }
    db_append(resp, "],\"last_ts\":");
    db_printf(resp, "%lld,\"last_count\":%d,\"last_mode\":", l_ts, l_cnt);
    db_append_json_str(resp, l_mode);
    db_append(resp, "}");

    free(frz_json);
    free(apps);
    free(running);
}

typedef struct {
    const char *pkg;
    int is_soft;
    int sdk_v;
    int rc;
} HibStopJob;

static void *hib_stop_worker_fn(void *arg) {
    HibStopJob *job = (HibStopJob *)arg;
    if (!job || !job->pkg || g_stop) {
        if (job) job->rc = -1;
        return NULL;
    }
    int rc;
    if (job->is_soft) {
        rc = run_am_arg2(job->sdk_v >= 35 ? "stop-app" : "kill", job->pkg, NULL);
        if (rc == 0 && !g_stop) {
            run_am_arg2("make-uid-idle", job->pkg, NULL);
            if (!g_stop) run_am_arg2("set-inactive", job->pkg, "true");
        }
    } else {
        rc = run_am_arg2("force-stop", job->pkg, NULL);
    }
    job->rc = rc;
    return NULL;
}

static void run_hibernation_sweep(const FlowConfig *cfg_in, const char *req_mode,
                                  int skip_frozen, DynBuf *resp) {
    pthread_mutex_lock(&g_hib_mu);
    struct timespec ts0, ts1;
    clock_gettime(CLOCK_MONOTONIC, &ts0);
    refresh_home_ime_cached(0);

    FlowConfig lcfg;
    const FlowConfig *use_cfg = cfg_in;
    if (!use_cfg) {
        maybe_reload_config(&lcfg, 1);
        use_cfg = &lcfg;
    }
    const char *mode = (req_mode && (strcmp(req_mode, "soft") == 0 || strcmp(req_mode, "deep") == 0))
                           ? req_mode
                           : use_cfg->hibernator_mode;
    int is_soft = (strcmp(mode, "soft") == 0);
    const char *eff_mode = is_soft ? "soft" : "deep";

    char (*targets)[MAX_PKG_LEN] = calloc(256, MAX_PKG_LEN);
    RunningPkgFreeze *running = calloc(256, sizeof(RunningPkgFreeze));
    int tcnt = targets ? load_hib_targets(targets, 256) : 0;
    int rcnt = 0;

    if (running && tcnt > 0) {
        scan_running_user_pkgs_freeze(running, &rcnt, 256, skip_frozen,
                                      (const char (*)[MAX_PKG_LEN])targets, tcnt);
    }

    /* Foreground + visible/PiP/split-screen app packages */
    char fg_pkgs[32][MAX_PKG_LEN];
    int fg_cnt = 0;
    if (rcnt > 0 && is_screen_on(g_hw_ptr) && g_hw_ptr && g_hw_ptr->top_app_procs[0]) {
        FILE *tf = fopen(g_hw_ptr->top_app_procs, "r");
        if (tf) {
            char pstr[32];
            while (fgets(pstr, sizeof(pstr), tf) && fg_cnt < 32) {
                long pid = atol(pstr);
                if (pid <= 1) continue;
                char path[64], adj[16], cmd[MAX_PKG_LEN];
                snprintf(path, sizeof(path), "/proc/%ld/oom_score_adj", pid);
                if (read_file_str(path, adj, sizeof(adj)) != 0 || atoi(adj) > 200) continue;
                snprintf(path, sizeof(path), "/proc/%ld/cmdline", pid);
                int fd = open(path, O_RDONLY);
                if (fd < 0) continue;
                ssize_t n = read(fd, cmd, sizeof(cmd) - 1);
                close(fd);
                if (n <= 0) continue;
                cmd[n] = '\0';
                char *c = strchr(cmd, ':');
                if (c) *c = '\0';
                if (cmd[0]) snprintf(fg_pkgs[fg_cnt++], MAX_PKG_LEN, "%s", cmd);
            }
            fclose(tf);
        }
    }

    int hibernated = 0, failed = 0, skipped_fg = 0, skipped_media = 0;
    int skipped_frozen = 0, already_idle = 0;
    const char *cands[256];
    int cand_cnt = 0;

    for (int i = 0; i < tcnt; i++) {
        const char *pkg = targets[i];
        if (is_protected_pkg(pkg, g_hw_ptr)) {
            skipped_fg++;
            continue;
        }
        int is_fg = 0;
        for (int k = 0; k < fg_cnt; k++) {
            if (strcmp(fg_pkgs[k], pkg) == 0) { is_fg = 1; break; }
        }
        if (is_fg) {
            skipped_fg++;
            continue;
        }
        int ridx = -1;
        for (int j = 0; j < rcnt; j++) {
            if (strcmp(running[j].pkg, pkg) == 0) { ridx = j; break; }
        }
        if (ridx < 0 || running[ridx].pid_count <= 0) {
            already_idle++;
            continue;
        }
        int is_frozen = (running[ridx].pid_count >= 1 && running[ridx].all_frozen) ? 1 : 0;
        if (skip_frozen && is_frozen) {
            skipped_frozen++;
            continue;
        }
        cands[cand_cnt++] = pkg;
    }

    /* Only pay dumpsys media_session IPC cost if skip_media is ON and >=1 stoppable candidate exists. */
    const char *to_stop[256];
    int stop_cnt = 0;
    if (cand_cnt > 0 && use_cfg->hibernator_skip_media) {
        char med_pkgs[16][MAX_PKG_LEN];
        int med_cnt = 0;
        DynBuf ms;
        db_init(&ms, 2048);
        char *argv[] = {"dumpsys", "media_session", NULL};
        run_exec_capture("/system/bin/dumpsys", argv, &ms);
        if (ms.data) {
            char cur_p[MAX_PKG_LEN] = {0};
            int sess_active = -1;
            char *sv = NULL;
            for (char *ln = strtok_r(ms.data, "\n", &sv); ln; ln = strtok_r(NULL, "\n", &sv)) {
                char *pk = strstr(ln, "package=");
                if (pk) {
                    pk += 8;
                    size_t k = 0;
                    while (pk[k] && (isalnum((unsigned char)pk[k]) || pk[k] == '.' || pk[k] == '_') &&
                           k + 1 < sizeof(cur_p)) {
                        cur_p[k] = pk[k];
                        k++;
                    }
                    cur_p[k] = '\0';
                    sess_active = -1;
                }
                if (strstr(ln, "active=true")) sess_active = 1;
                else if (strstr(ln, "active=false")) sess_active = 0;
                if (strstr(ln, "state=PlaybackState") && sess_active != 0 &&
                    (strstr(ln, "state=PLAYING") || strstr(ln, "state=BUFFERING") ||
                     strstr(ln, "state=3,") || strstr(ln, "state=3)") ||
                     strstr(ln, "state=6,") || strstr(ln, "state=6)")) &&
                    cur_p[0] && med_cnt < 16) {
                    snprintf(med_pkgs[med_cnt++], MAX_PKG_LEN, "%s", cur_p);
                }
            }
        }
        db_free(&ms);
        for (int i = 0; i < cand_cnt; i++) {
            int is_med = 0;
            for (int k = 0; k < med_cnt; k++) {
                if (strcmp(med_pkgs[k], cands[i]) == 0) { is_med = 1; break; }
            }
            if (is_med) skipped_media++;
            else to_stop[stop_cnt++] = cands[i];
        }
    } else {
        for (int i = 0; i < cand_cnt; i++) to_stop[stop_cnt++] = cands[i];
    }

    /* Run up to 4 concurrent worker threads (each execs am with 15s cap) so lock_fd/sockets never leak. */
    if (!g_test_ipc_mode && stop_cnt > 0) {
        int sdk_v = g_hw_ptr ? g_hw_ptr->sdk_int : 35;
        int idx = 0;
        while (idx < stop_cnt && !g_stop) {
            int batch = stop_cnt - idx;
            if (batch > 4) batch = 4;
            pthread_t ths[4];
            int created[4] = {0, 0, 0, 0};
            HibStopJob jobs[4];
            for (int b = 0; b < batch; b++) {
                jobs[b].pkg = to_stop[idx + b];
                jobs[b].is_soft = is_soft;
                jobs[b].sdk_v = sdk_v;
                jobs[b].rc = -1;
                if (pthread_create(&ths[b], NULL, hib_stop_worker_fn, &jobs[b]) == 0) {
                    created[b] = 1;
                } else {
                    hib_stop_worker_fn(&jobs[b]);
                }
            }
            for (int b = 0; b < batch; b++) {
                if (created[b]) pthread_join(ths[b], NULL);
                if (jobs[b].rc == 0) hibernated++;
                else failed++;
            }
            idx += batch;
        }
    } else if (g_test_ipc_mode) {
        hibernated = stop_cnt;
    }

    if (!g_test_ipc_mode && (!skip_frozen || hibernated > 0)) {
        char tmp_hl[192];
        snprintf(tmp_hl, sizeof(tmp_hl), "%s.tmp", HIB_LAST_PATH);
        FILE *lf = fopen(tmp_hl, "w");
        if (lf) {
            fprintf(lf, "%lld|%d|%s|%d|%d\n",
                    (long long)time(NULL), hibernated, eff_mode, skipped_fg, skipped_media);
            fclose(lf);
            chmod(tmp_hl, 0644);
            rename(tmp_hl, HIB_LAST_PATH);
        }
    }

    clock_gettime(CLOCK_MONOTONIC, &ts1);
    long elapsed_ms = (long)(timespec_diff_sec(&ts1, &ts0) * 1000.0 + 0.5);
    if (resp) {
        db_printf(resp,
                  "{\"ok\":true,\"mode\":\"%s\",\"hibernated\":%d,\"failed\":%d,"
                  "\"skipped_fg\":%d,\"skipped_media\":%d,\"skipped_frozen\":%d,"
                  "\"already_idle\":%d,\"total_listed\":%d,\"elapsed_ms\":%ld}",
                  eff_mode, hibernated, failed, skipped_fg, skipped_media,
                  skipped_frozen, already_idle, tcnt, elapsed_ms);
    }
    free(targets);
    free(running);
    pthread_mutex_unlock(&g_hib_mu);
}

static void handle_api_hib_now(const char *body, DynBuf *resp) {
    char req_mode[16] = {0};
    if (body && body[0]) json_get_str(body, "mode", req_mode, sizeof(req_mode));
    run_hibernation_sweep(NULL, req_mode[0] ? req_mode : NULL, 0, resp);
}

static void *auto_hib_thread_fn(void *arg) {
    FlowConfig *hcfg = (FlowConfig *)arg;
    if (!hcfg) return NULL;
    FlowConfig cfg = *hcfg;
    free(hcfg);
    set_thread_bg_prio();
    if (!g_stop) {
        run_hibernation_sweep(&cfg, NULL, 1, NULL);
    }
    return NULL;
}

static void run_cached_ctl_get(IpcCache *cache, const char *ctl_cmd, int force, DynBuf *resp, int *http_code) {
    time_t now = time(NULL);
    if (!force && cache) {
        size_t clen = 0;
        char *cached = cache_get_copy(cache, now, &clen);
        if (cached) {
            db_append_n(resp, cached, clen);
            free(cached);
            return;
        }
    }
    DynBuf out;
    db_init(&out, 4096);
    pthread_mutex_lock(&g_ctl_mu);
    char *argv[] = {"sh", CTL_BIN_PATH, (char *)ctl_cmd, NULL};
    int rc = run_exec_capture("/system/bin/sh", argv, &out);
    pthread_mutex_unlock(&g_ctl_mu);
    if (rc == -2) {
        *http_code = 504;
        db_append(resp, "{\"ok\":false,\"err\":\"timeout\"}");
    } else if (out.len > 0 && out.data[0] == '{') {
        if (cache && rc == 0) cache_put_copy(cache, out.data, out.len, now);
        db_append_n(resp, out.data, out.len);
    } else {
        db_printf(resp, "{\"ok\":false,\"err\":\"ctl_empty\",\"rc\":%d}", rc);
    }
    db_free(&out);
}

static void handle_api_qs_state(DynBuf *resp) {
    QsSnapshot q;
    pthread_mutex_lock(&g_ipc_mu);
    q = g_qs_snap;
    pthread_mutex_unlock(&g_ipc_mu);

    db_append(resp, "{\"ok\":true,\"bypass_charging\":");
    db_append(resp, q.bypass_charging ? "true" : "false");
    db_append(resp, ",\"bypass_supported\":");
    db_append(resp, q.bypass_supported ? "true" : "false");
    db_append(resp, ",\"usb_online\":");
    db_append(resp, q.usb_online ? "true" : "false");
    db_append(resp, ",\"charge_state\":");
    db_append_json_str(resp, q.charge_state);
    db_append(resp, ",\"saver_active\":");
    db_append(resp, q.saver_active ? "true" : "false");
    db_append(resp, ",\"battery_saver_enabled\":");
    db_append(resp, q.battery_saver_enabled ? "true" : "false");
    db_append(resp, ",\"battery_saver_auto_enabled\":");
    db_append(resp, q.battery_saver_auto_enabled ? "true" : "false");
    db_append(resp, ",\"battery_saver_level\":");
    db_append_json_str(resp, q.battery_saver_level);
    db_append(resp, ",\"auto_sleep_active\":");
    db_append(resp, q.auto_sleep_active ? "true" : "false");
    db_append(resp, ",\"scroll_mode\":");
    db_append_json_str(resp, q.scroll_mode);
    db_append(resp, ",\"hibernator_enabled\":");
    db_append(resp, q.hibernator_enabled ? "true" : "false");
    db_printf(resp, ",\"hib_listed\":%d,\"game_booster_enabled\":%s,\"game_active\":%s,\"game_pkg\":",
              q.hib_listed,
              q.game_booster_enabled ? "true" : "false",
              q.game_active ? "true" : "false");
    db_append_json_str(resp, q.game_pkg);
    db_append(resp, ",\"game_mode_level\":");
    db_append_json_str(resp, q.game_mode_level);
    db_printf(resp, ",\"capacity\":%d,\"signed_ma\":%ld,\"temp_c\":%.1f}",
              q.capacity, q.signed_ma, q.temp_c);
}

static void handle_api_qs_toggle(const char *body, DynBuf *resp, int *http_code) {
    char tile[32], preferred[32] = {0};
    if (json_get_str(body, "tile", tile, sizeof(tile)) != 0) {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"missing_tile\"}");
        return;
    }
    json_get_str(body, "preferred", preferred, sizeof(preferred));

    QsSnapshot q;
    pthread_mutex_lock(&g_ipc_mu);
    q = g_qs_snap;
    pthread_mutex_unlock(&g_ipc_mu);

    const char *key = NULL;
    const char *new_val = NULL;
    int active = 0;

    if (strcmp(tile, "bypass") == 0) {
        if (!q.bypass_supported) {
            *http_code = 400;
            db_append(resp, "{\"ok\":false,\"err\":\"bypass_unsupported\"}");
            return;
        }
        key = "bypass_charging";
        active = !q.bypass_charging;
        new_val = active ? "1" : "0";
    } else if (strcmp(tile, "saver") == 0) {
        key = "battery_saver_enabled";
        int currently_on = q.saver_active || q.battery_saver_enabled;
        active = currently_on ? 0 : 1;
        new_val = active ? "1" : "0";
    } else if (strcmp(tile, "hibernator") == 0) {
        key = "hibernator_enabled";
        active = !q.hibernator_enabled;
        new_val = active ? "1" : "0";
    } else if (strcmp(tile, "game") == 0) {
        key = "game_booster_enabled";
        active = !q.game_booster_enabled;
        new_val = active ? "1" : "0";
    } else if (strcmp(tile, "physics") == 0) {
        key = "scroll_mode";
        if (strcmp(q.scroll_mode, "stock") == 0) {
            if (strcmp(preferred, "long_glide") == 0 || strcmp(preferred, "smooth") == 0 ||
                strcmp(preferred, "silky") == 0 || strcmp(preferred, "snappy") == 0) {
                new_val = preferred;
            } else {
                new_val = "silky";
            }
            active = 1;
        } else {
            new_val = "stock";
            active = 0;
        }
    } else {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"unknown_tile\"}");
        return;
    }

    if (g_test_ipc_mode) {
        db_printf(resp, "{\"ok\":true,\"tile\":\"%s\",\"key\":\"%s\",\"val\":\"%s\",\"active\":%s,\"dry_run\":true}",
                  tile, key, new_val, active ? "true" : "false");
        return;
    }

    DynBuf out;
    db_init(&out, 256);
    pthread_mutex_lock(&g_ctl_mu);
    char *argv[] = {"sh", CTL_BIN_PATH, "set_conf", (char *)key, (char *)new_val, NULL};
    int rc = run_exec_capture_timeout("/system/bin/sh", argv, &out, 25);
    if (rc == 0 && strcmp(tile, "saver") == 0 && !active && q.battery_saver_auto_enabled) {
        char *argv_auto[] = {"sh", CTL_BIN_PATH, "set_conf", "battery_saver_auto_enabled", "0", NULL};
        int rc2 = run_exec_capture_timeout("/system/bin/sh", argv_auto, &out, 25);
        if (rc2 != 0) rc = rc2;
    }
    pthread_mutex_unlock(&g_ctl_mu);
    db_free(&out);

    if (rc == 0) {
        pthread_mutex_lock(&g_ipc_mu);
        if (strcmp(tile, "bypass") == 0) {
            g_qs_snap.bypass_charging = active;
            snprintf(g_qs_snap.charge_state, sizeof(g_qs_snap.charge_state), "%s",
                     (active && q.usb_online) ? "bypass" : (q.usb_online ? "charging" : "discharging"));
        } else if (strcmp(tile, "saver") == 0) {
            g_qs_snap.battery_saver_enabled = active;
            g_qs_snap.saver_active = active;
            if (!active) g_qs_snap.battery_saver_auto_enabled = 0;
        } else if (strcmp(tile, "hibernator") == 0) {
            g_qs_snap.hibernator_enabled = active;
        } else if (strcmp(tile, "game") == 0) {
            g_qs_snap.game_booster_enabled = active;
        } else if (strcmp(tile, "physics") == 0) {
            snprintf(g_qs_snap.scroll_mode, sizeof(g_qs_snap.scroll_mode), "%s", new_val);
        }
        pthread_mutex_unlock(&g_ipc_mu);
        unsigned long req_seq = wake_main_loop(1);
        wait_for_cfg_reload_done(req_seq, 1200);
    } else {
        *http_code = (rc == -2) ? 504 : 500;
    }

    db_printf(resp, "{\"ok\":%s,\"tile\":\"%s\",\"key\":\"%s\",\"val\":\"%s\",\"active\":%s,\"rc\":%d}",
              (rc == 0) ? "true" : "false", tile, key, new_val, active ? "true" : "false", rc);
}

static void handle_api_ctl(const char *body, DynBuf *resp, int *http_code) {
    char cmd[64];
    if (json_get_str(body, "cmd", cmd, sizeof(cmd)) != 0) {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"missing_cmd\"}");
        return;
    }

    static const char *const allowed_cmds[] = {
        "set_conf", "set_kernel", "restore_flow_kernel", "set_kcal",
        "game_toggle", "game_profile", "game_downscale",
        "hibernate_toggle", "freeze_toggle", "doze_wl_toggle",
        "test_bypass", "charge_full_once", "maintenance",
        "export_config", "import_config", "export_error_log", "apply_overlays",
        "clear_app_cache", "export_apk",
        "firewall_toggle", "firewall_apply",
        "adblock_apply", "adblock_update", "adblock_whitelist",
        "appctrl_autostart", "appctrl_op", "appctrl_debloat",
        NULL
    };
    int allowed = 0;
    for (int i = 0; allowed_cmds[i]; i++) {
        if (strcmp(cmd, allowed_cmds[i]) == 0) { allowed = 1; break; }
    }
    if (!allowed) {
        *http_code = 403;
        db_append(resp, "{\"ok\":false,\"err\":\"cmd_forbidden\"}");
        return;
    }

    char (*args)[PATH_MAX] = calloc(10, sizeof(char[PATH_MAX]));
    if (!args) {
        *http_code = 500;
        db_append(resp, "{\"ok\":false,\"err\":\"oom\"}");
        return;
    }
    int acnt = json_get_str_array(body, "args", args, 8);
    for (int i = 0; i < acnt; i++) {
        if (!is_safe_ctl_arg(args[i], 0)) {
            free(args);
            *http_code = 400;
            db_append(resp, "{\"ok\":false,\"err\":\"unsafe_arg\"}");
            return;
        }
    }

    if (g_test_ipc_mode) {
        free(args);
        db_printf(resp, "{\"ok\":true,\"cmd\":\"%s\",\"dry_run\":true}", cmd);
        return;
    }

    char *argv[12];
    argv[0] = "sh";
    argv[1] = CTL_BIN_PATH;
    argv[2] = cmd;
    for (int i = 0; i < acnt; i++) argv[3 + i] = args[i];
    argv[3 + acnt] = NULL;

    int is_heavy = (strcmp(cmd, "maintenance") == 0 || strcmp(cmd, "adblock_update") == 0);
    int exec_tmo = is_heavy ? 120 : 45;
    int need_wake = (strcmp(cmd, "set_conf") == 0 || strcmp(cmd, "charge_full_once") == 0 ||
                     strcmp(cmd, "game_toggle") == 0 || strcmp(cmd, "game_profile") == 0 ||
                     strcmp(cmd, "restore_flow_kernel") == 0 || strcmp(cmd, "set_kernel") == 0 ||
                     strcmp(cmd, "set_kcal") == 0 || strcmp(cmd, "import_config") == 0 ||
                     strcmp(cmd, "adblock_apply") == 0 || strcmp(cmd, "adblock_update") == 0 ||
                     strcmp(cmd, "adblock_whitelist") == 0);

    pthread_mutex_t *mu = is_heavy ? &g_heavy_ctl_mu : &g_ctl_mu;
    pthread_mutex_lock(mu);
    int rc = run_exec_capture_timeout("/system/bin/sh", argv, resp, exec_tmo);
    pthread_mutex_unlock(mu);

    if (rc == -2) {
        free(args);
        resp->len = 0;
        if (resp->data) resp->data[0] = '\0';
        *http_code = 504;
        db_append(resp, "{\"ok\":false,\"err\":\"timeout\"}");
        return;
    }

    if (strcmp(cmd, "set_conf") == 0 && acnt >= 2 && strcmp(args[0], "recycle_bin_enabled") == 0) {
        g_cfg_recycle_bin = (atoi(args[1]) != 0);
    }

    if (strcmp(cmd, "import_config") == 0 || strcmp(cmd, "appctrl_debloat") == 0) {
        ipc_invalidate_caches("all");
    } else if (strcmp(cmd, "game_toggle") == 0 || strcmp(cmd, "game_profile") == 0 ||
               strcmp(cmd, "game_downscale") == 0 || strcmp(cmd, "hibernate_toggle") == 0 ||
               strcmp(cmd, "freeze_toggle") == 0) {
        ipc_invalidate_caches("hib");
    } else if (strcmp(cmd, "doze_wl_toggle") == 0) {
        ipc_invalidate_caches("doze");
    } else if (strcmp(cmd, "clear_app_cache") == 0 || strcmp(cmd, "export_apk") == 0 ||
               strcmp(cmd, "export_config") == 0 || strcmp(cmd, "export_error_log") == 0 ||
               strcmp(cmd, "maintenance") == 0) {
        ipc_invalidate_caches("storage");
    } else if (strcmp(cmd, "firewall_toggle") == 0 || strcmp(cmd, "firewall_apply") == 0) {
        ipc_invalidate_caches("firewall");
    } else if (strcmp(cmd, "adblock_apply") == 0 || strcmp(cmd, "adblock_update") == 0 ||
               strcmp(cmd, "adblock_whitelist") == 0) {
        ipc_invalidate_caches("adblock");
    } else if (strcmp(cmd, "appctrl_autostart") == 0 || strcmp(cmd, "appctrl_op") == 0) {
        ipc_invalidate_caches("appctrl");
    } else if (strcmp(cmd, "set_conf") == 0 && acnt >= 1) {
        if (strcmp(args[0], "firewall_enabled") == 0) ipc_invalidate_caches("firewall");
        else if (strcmp(args[0], "adblock_enabled") == 0 ||
                 strcmp(args[0], "adblock_mode") == 0 ||
                 strcmp(args[0], "adblock_dns_host") == 0) {
            ipc_invalidate_caches("adblock");
        }
    }

    if (need_wake) {
        unsigned long req_seq = wake_main_loop(1);
        wait_for_cfg_reload_done(req_seq, 1200);
    }
    free(args);

    if (resp->len == 0) {
        db_printf(resp, "{\"ok\":%s,\"rc\":%d}", (rc == 0) ? "true" : "false", rc);
    }
}

static int send_all_fd(int fd, const char *buf, size_t len) {
    size_t sent = 0;
    while (sent < len) {
        ssize_t w = send(fd, buf + sent, len - sent, MSG_NOSIGNAL);
        if (w <= 0) {
            if (w < 0 && errno == EINTR) continue;
            return -1;
        }
        sent += (size_t)w;
    }
    return 0;
}

static void send_http_binary(int fd, int status, const char *ctype,
                             const void *body, size_t blen, const char *cache_ctrl) {
    const char *st_txt = (status == 200) ? "OK" :
                         (status == 400) ? "Bad Request" :
                         (status == 401) ? "Unauthorized" :
                         (status == 403) ? "Forbidden" :
                         (status == 404) ? "Not Found" :
                         (status == 409) ? "Conflict" :
                         (status == 413) ? "Payload Too Large" :
                         (status == 503) ? "Service Unavailable" :
                         (status == 504) ? "Gateway Timeout" : "Internal Server Error";
    char hdr[320];
    int hlen = snprintf(hdr, sizeof(hdr),
                        "HTTP/1.1 %d %s\r\n"
                        "Content-Type: %s\r\n"
                        "Cache-Control: %s\r\n"
                        "Connection: close\r\n"
                        "Content-Length: %zu\r\n\r\n",
                        status, st_txt,
                        ctype ? ctype : "application/octet-stream",
                        cache_ctrl ? cache_ctrl : "no-store",
                        blen);
    if (hlen > 0 && send_all_fd(fd, hdr, (size_t)hlen) != 0) return;
    if (body && blen > 0) (void)send_all_fd(fd, (const char *)body, blen);
}

static void send_http_json(int fd, int status, const char *body, size_t blen) {
    send_http_binary(fd, status, "application/json; charset=utf-8", body, blen, "no-store");
}

static char *read_file_alloc_bounded(const char *path, size_t max_bytes, size_t *out_len) {
    if (out_len) *out_len = 0;
    int fd = open(path, O_RDONLY);
    if (fd < 0) return NULL;
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size <= 0 || (size_t)st.st_size > max_bytes) {
        close(fd);
        return NULL;
    }
    size_t sz = (size_t)st.st_size;
    char *buf = malloc(sz + 1);
    if (!buf) {
        close(fd);
        return NULL;
    }
    size_t got = 0;
    while (got < sz) {
        ssize_t r = read(fd, buf + got, sz - got);
        if (r < 0) {
            if (errno == EINTR) continue;
            free(buf);
            close(fd);
            return NULL;
        }
        if (r == 0) break;
        got += (size_t)r;
    }
    close(fd);
    buf[got] = '\0';
    if (got == 0) {
        free(buf);
        return NULL;
    }
    if (out_len) *out_len = got;
    return buf;
}

static void run_meta_sync_blocking(int if_changed) {
    DynBuf out;
    db_init(&out, 256);
    if (if_changed) {
        char *argv[] = {"sh", CTL_BIN_PATH, "sync_app_meta", "if_changed", NULL};
        run_exec_capture("/system/bin/sh", argv, &out);
    } else {
        char *argv[] = {"sh", CTL_BIN_PATH, "sync_app_meta", NULL};
        run_exec_capture("/system/bin/sh", argv, &out);
    }
    db_free(&out);
}

static void *meta_warmup_thread_fn(void *arg) {
    (void)arg;
    set_thread_bg_prio();
    for (int i = 0; i < 30 && !g_stop; i++) {
        struct timespec req = {0, 100000000L};
        nanosleep(&req, NULL);
    }
    if (!g_stop) {
        pthread_mutex_lock(&g_meta_mu);
        run_meta_sync_blocking(1);
        pthread_mutex_unlock(&g_meta_mu);
    }
    return NULL;
}

static void handle_api_app_meta(int force, DynBuf *resp) {
    size_t flen = 0;
    char *raw = force ? NULL : read_file_alloc_bounded(APP_LABELS_PATH, 1024 * 1024, &flen);
    if (!raw || raw[0] != '{') {
        free(raw);
        raw = NULL;
        if (!g_test_ipc_mode) {
            pthread_mutex_lock(&g_meta_mu);
            if (!force) {
                raw = read_file_alloc_bounded(APP_LABELS_PATH, 1024 * 1024, &flen);
            }
            if (!raw || raw[0] != '{') {
                free(raw);
                run_meta_sync_blocking(0);
                raw = read_file_alloc_bounded(APP_LABELS_PATH, 1024 * 1024, &flen);
            }
            pthread_mutex_unlock(&g_meta_mu);
        }
    }
    if (raw && raw[0] == '{' && flen >= 2) {
        db_append(resp, "{\"ok\":true,\"labels\":");
        db_append_n(resp, raw, flen);
        db_append(resp, "}");
    } else {
        db_append(resp, "{\"ok\":false,\"err\":\"meta_unavailable\",\"labels\":{}}");
    }
    free(raw);
}

static int handle_api_app_icon(int cfd, const char *query) {
    char pkg[160] = {0};
    query_get_param(query, "pkg", pkg, sizeof(pkg));
    if (!pkg[0] || strstr(pkg, "..") != NULL || !is_valid_pkg_name(pkg)) {
        const char bad[] = "{\"ok\":false,\"err\":\"invalid_pkg\"}";
        send_http_json(cfd, 400, bad, sizeof(bad) - 1);
        return 1;
    }

    char ipath[256];
    snprintf(ipath, sizeof(ipath), "%s/%s.png", APP_ICONS_DIR, pkg);
    size_t ilen = 0;
    char *png = read_file_alloc_bounded(ipath, 512 * 1024, &ilen);
    if (!png && !g_test_ipc_mode) {
        int slot_ok = 0;
        pthread_mutex_lock(&g_ipc_mu);
        if (g_media_inflight < 4) {
            g_media_inflight++;
            slot_ok = 1;
        }
        pthread_mutex_unlock(&g_ipc_mu);
        if (!slot_ok) {
            const char busy[] = "{\"ok\":false,\"err\":\"media_busy\"}";
            send_http_json(cfd, 503, busy, sizeof(busy) - 1);
            return 1;
        }
        pthread_mutex_lock(&g_meta_mu);
        png = read_file_alloc_bounded(ipath, 512 * 1024, &ilen);
        if (!png) {
            DynBuf out;
            db_init(&out, 128);
            char *argv[] = {"sh", CTL_BIN_PATH, "fetch_app_icon", pkg, NULL};
            run_exec_capture("/system/bin/sh", argv, &out);
            db_free(&out);
            png = read_file_alloc_bounded(ipath, 512 * 1024, &ilen);
        }
        pthread_mutex_unlock(&g_meta_mu);
        pthread_mutex_lock(&g_ipc_mu);
        if (g_media_inflight > 0) g_media_inflight--;
        pthread_mutex_unlock(&g_ipc_mu);
    }

    static const unsigned char png_sig[8] = {0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a};
    if (png && ilen > 16 && memcmp(png, png_sig, 8) == 0) {
        send_http_binary(cfd, 200, "image/png", png, ilen, "public, max-age=86400");
        free(png);
        return 1;
    }
    free(png);
    const char nf[] = "{\"ok\":false,\"err\":\"icon_not_found\"}";
    send_http_json(cfd, 404, nf, sizeof(nf) - 1);
    return 1;
}

static uint64_t fnv1a64_bytes(uint64_t h, const unsigned char *p, size_t n) {
    for (size_t i = 0; i < n; i++) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

static void prune_thumbs_dir_if_needed(void) {
    DIR *d = opendir(THUMBS_DIR);
    if (!d) return;
    int cnt = 0;
    struct dirent *de;
    char (*victims)[300] = calloc(128, sizeof(char[300]));
    int vcnt = 0;
    while ((de = readdir(d)) != NULL) {
        if (de->d_name[0] == '.') continue;
        cnt++;
        if (cnt > 400 && victims && vcnt < 128) {
            snprintf(victims[vcnt++], 300, "%s/%.250s", THUMBS_DIR, de->d_name);
        }
    }
    closedir(d);
    if (victims) {
        for (int i = 0; i < vcnt; i++) unlink(victims[i]);
        free(victims);
    }
}

static int handle_api_files_raw(int cfd, const char *query) {
    char rawp[PATH_MAX] = {0}, cp[PATH_MAX];
    query_get_param(query, "path", rawp, sizeof(rawp));
    int perr = 0;
    if (sanitize_sdcard_path_mode(rawp, cp, sizeof(cp), 0, &perr) != 0) {
        const char err[] = "{\"ok\":false,\"err\":\"path_forbidden\"}";
        send_http_json(cfd, (perr == ENOENT) ? 404 : 403, err, sizeof(err) - 1);
        return 1;
    }
    int fd = open(cp, O_RDONLY);
    if (fd < 0) {
        const char err[] = "{\"ok\":false,\"err\":\"open_failed\"}";
        send_http_json(cfd, 404, err, sizeof(err) - 1);
        return 1;
    }
    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0 ||
        st.st_size > (off_t)(256LL * 1024LL * 1024LL)) {
        close(fd);
        const char err[] = "{\"ok\":false,\"err\":\"file_too_large_or_invalid\"}";
        send_http_json(cfd, 400, err, sizeof(err) - 1);
        return 1;
    }
    struct timeval tv = {30, 0};
    setsockopt(cfd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    char hdr[256];
    int hlen = snprintf(hdr, sizeof(hdr),
                        "HTTP/1.1 200 OK\r\n"
                        "Content-Type: application/octet-stream\r\n"
                        "Cache-Control: no-store\r\n"
                        "Connection: close\r\n"
                        "Content-Length: %lld\r\n\r\n",
                        (long long)st.st_size);
    if (hlen > 0 && send_all_fd(cfd, hdr, (size_t)hlen) == 0) {
        char buf[32768];
        off_t rem = st.st_size;
        while (rem > 0) {
            size_t want = (rem > (off_t)sizeof(buf)) ? sizeof(buf) : (size_t)rem;
            ssize_t r = read(fd, buf, want);
            if (r < 0) {
                if (errno == EINTR) continue;
                break;
            }
            if (r == 0) break;
            if (send_all_fd(cfd, buf, (size_t)r) != 0) break;
            rem -= (off_t)r;
        }
    }
    close(fd);
    return 1;
}

static int handle_api_files_thumb(int cfd, const char *query) {
    char rawp[PATH_MAX] = {0}, apk_s[8] = {0}, cp[PATH_MAX];
    query_get_param(query, "path", rawp, sizeof(rawp));
    query_get_param(query, "apk", apk_s, sizeof(apk_s));
    int is_apk = (strcmp(apk_s, "1") == 0);
    int perr = 0;
    if (sanitize_sdcard_path_mode(rawp, cp, sizeof(cp), 0, &perr) != 0) {
        const char err[] = "{\"ok\":false,\"err\":\"path_forbidden\"}";
        send_http_json(cfd, (perr == ENOENT) ? 404 : 403, err, sizeof(err) - 1);
        return 1;
    }
    struct stat st;
    if (lstat(cp, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) {
        const char err[] = "{\"ok\":false,\"err\":\"not_found\"}";
        send_http_json(cfd, 404, err, sizeof(err) - 1);
        return 1;
    }
    const char *dot = strrchr(cp, '.');
    const char *ext = (dot && dot[1]) ? (dot + 1) : "";
    if (is_apk) {
        if (strcasecmp(ext, "apk") != 0) {
            const char err[] = "{\"ok\":false,\"err\":\"not_apk\"}";
            send_http_json(cfd, 400, err, sizeof(err) - 1);
            return 1;
        }
    } else {
        static const char *const thumb_exts[] = {"jpg", "jpeg", "png", "webp", "gif", "bmp", "heic", "heif", NULL};
        if (!ext_in_list(ext, thumb_exts)) {
            const char err[] = "{\"ok\":false,\"err\":\"not_image\"}";
            send_http_json(cfd, 400, err, sizeof(err) - 1);
            return 1;
        }
    }

    char key[PATH_MAX + 64];
    int klen = snprintf(key, sizeof(key), "%s|%lld|%llu|%d",
                        cp, (long long)st.st_mtime, (unsigned long long)st.st_size, is_apk);
    uint64_t h = fnv1a64_bytes(14695981039346656037ULL, (const unsigned char *)key, (size_t)klen);
    char tpath[256];
    snprintf(tpath, sizeof(tpath), "%s/%016llx.%s", THUMBS_DIR,
             (unsigned long long)h, is_apk ? "png" : "jpg");

    size_t tlen = 0;
    char *data = read_file_alloc_bounded(tpath, 512 * 1024, &tlen);
    if (!data && !g_test_ipc_mode) {
        int slot_ok = 0;
        pthread_mutex_lock(&g_ipc_mu);
        if (g_media_inflight < 4) {
            g_media_inflight++;
            slot_ok = 1;
        }
        pthread_mutex_unlock(&g_ipc_mu);
        if (!slot_ok) {
            const char busy[] = "{\"ok\":false,\"err\":\"media_busy\"}";
            send_http_json(cfd, 503, busy, sizeof(busy) - 1);
            return 1;
        }
        pthread_mutex_lock(&g_meta_mu);
        data = read_file_alloc_bounded(tpath, 512 * 1024, &tlen);
        if (!data) {
            ensure_dir(THUMBS_DIR, 0755);
            prune_thumbs_dir_if_needed();
            DynBuf out;
            db_init(&out, 128);
            char *argv[] = {"sh", CTL_BIN_PATH, is_apk ? "make_apk_icon" : "make_thumb", cp, tpath, NULL};
            run_exec_capture("/system/bin/sh", argv, &out);
            db_free(&out);
            data = read_file_alloc_bounded(tpath, 512 * 1024, &tlen);
        }
        pthread_mutex_unlock(&g_meta_mu);
        pthread_mutex_lock(&g_ipc_mu);
        if (g_media_inflight > 0) g_media_inflight--;
        pthread_mutex_unlock(&g_ipc_mu);
    }

    if (data && tlen > 32) {
        send_http_binary(cfd, 200, is_apk ? "image/png" : "image/jpeg",
                         data, tlen, "public, max-age=86400");
        free(data);
        return 1;
    }
    free(data);
    const char nf[] = "{\"ok\":false,\"err\":\"thumb_unavailable\"}";
    send_http_json(cfd, 404, nf, sizeof(nf) - 1);
    return 1;
}

#define MAX_DISK_APPS 1024
typedef struct {
    char pkg[128];
    unsigned long long app_b;
    unsigned long long data_b;
    unsigned long long cache_b;
    unsigned long long total_b;
    int user_app;
    int disabled;
    int has_ext_data;
    int unused_days;
} DiskApp;

static int cmp_diskapp_total_desc(const void *a, const void *b) {
    const DiskApp *da = (const DiskApp *)a;
    const DiskApp *db = (const DiskApp *)b;
    if (db->total_b > da->total_b) return 1;
    if (db->total_b < da->total_b) return -1;
    return strcmp(da->pkg, db->pkg);
}

static int find_diskapp_idx(const DiskApp *arr, int cnt, const char *pkg) {
    if (!pkg || !pkg[0]) return -1;
    for (int i = 0; i < cnt; i++) {
        if (arr[i].pkg[0] && strcmp(arr[i].pkg, pkg) == 0) return i;
    }
    return -1;
}

typedef struct {
    char pkg[128];
    char data_dir[256];
} PkgDataMap;

static int is_valid_disk_pkg(const char *s) {
    if (!s) return 0;
    size_t len = strlen(s);
    if (len < 3 || len >= 127) return 0;
    if (s[0] == '.' || s[len - 1] == '.') return 0;
    int has_dot = 0;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)s[i];
        if (c == '.') {
            if (s[i - 1] == '.') return 0;
            has_dot = 1;
            continue;
        }
        if (isalnum(c) || c == '_' || c == '-') continue;
        return 0;
    }
    return has_dot;
}

static unsigned long long sum_dir_fd_fast(int dfd, int depth, int *budget) {
    if (dfd < 0) return 0ULL;
    DIR *d = fdopendir(dfd);
    if (!d) {
        close(dfd);
        return 0ULL;
    }
    unsigned long long tot = 0ULL;
    struct dirent *de;
    while (*budget > 0 && (de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        unsigned char dt = de->d_type;
        if (dt == DT_LNK || dt == DT_FIFO || dt == DT_SOCK || dt == DT_CHR || dt == DT_BLK) continue;
        (*budget)--;
        if (dt == DT_DIR) {
            if (depth < 12) {
                int sfd = openat(dirfd(d), de->d_name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
                if (sfd >= 0) tot += sum_dir_fd_fast(sfd, depth + 1, budget);
            }
            continue;
        }
        struct stat st;
        if (fstatat(dirfd(d), de->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0) continue;
        if (S_ISLNK(st.st_mode)) continue;
        if (S_ISDIR(st.st_mode)) {
            if (depth < 12) {
                int sfd = openat(dirfd(d), de->d_name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
                if (sfd >= 0) tot += sum_dir_fd_fast(sfd, depth + 1, budget);
            }
        } else if (S_ISREG(st.st_mode)) {
            tot += (unsigned long long)st.st_size;
        }
    }
    closedir(d);
    return tot;
}

static unsigned long long sum_path_fast(const char *path, int max_budget) {
    if (!path || !path[0]) return 0ULL;
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (fd < 0) return 0ULL;
    int bgt = max_budget;
    return sum_dir_fd_fast(fd, 0, &bgt);
}

static void sum_app_data_fd_fast(int dfd, int depth, int in_cache, int *budget,
                                 unsigned long long *data_b, unsigned long long *cache_b) {
    if (dfd < 0) return;
    DIR *d = fdopendir(dfd);
    if (!d) {
        close(dfd);
        return;
    }
    struct dirent *de;
    while (*budget > 0 && (de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (strcmp(de->d_name, ".flow_trash") == 0) continue;
        unsigned char dt = de->d_type;
        if (dt == DT_LNK || dt == DT_FIFO || dt == DT_SOCK || dt == DT_CHR || dt == DT_BLK) continue;
        (*budget)--;
        if (dt == DT_DIR) {
            if (depth < 14) {
                int sub_cache = in_cache ||
                                (strcmp(de->d_name, "cache") == 0 ||
                                 strcmp(de->d_name, "code_cache") == 0);
                int sfd = openat(dirfd(d), de->d_name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
                if (sfd >= 0) sum_app_data_fd_fast(sfd, depth + 1, sub_cache, budget, data_b, cache_b);
            }
            continue;
        }
        struct stat st;
        if (fstatat(dirfd(d), de->d_name, &st, AT_SYMLINK_NOFOLLOW) != 0) continue;
        if (S_ISLNK(st.st_mode)) continue;
        if (S_ISDIR(st.st_mode)) {
            if (depth < 14) {
                int sub_cache = in_cache ||
                                (strcmp(de->d_name, "cache") == 0 ||
                                 strcmp(de->d_name, "code_cache") == 0);
                int sfd = openat(dirfd(d), de->d_name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
                if (sfd >= 0) sum_app_data_fd_fast(sfd, depth + 1, sub_cache, budget, data_b, cache_b);
            }
        } else if (S_ISREG(st.st_mode)) {
            if (in_cache) *cache_b += (unsigned long long)st.st_size;
            else *data_b += (unsigned long long)st.st_size;
        }
    }
    closedir(d);
}

static int scan_app_data_path(const char *path, int in_cache,
                              unsigned long long *data_b, unsigned long long *cache_b,
                              int *budget) {
    if (!path || !path[0]) return 0;
    int fd = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (fd < 0) return 0;
    sum_app_data_fd_fast(fd, 0, in_cache, budget, data_b, cache_b);
    return 1;
}

static int load_pkg_data_map(PkgDataMap *map, int max_n) {
    FILE *f = fopen("/data/system/packages.list", "r");
    if (!f) return 0;
    int cnt = 0;
    char line[1024];
    while (fgets(line, sizeof(line), f)) {
        char *p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (!*p || *p == '#') continue;
        char *savep = NULL;
        char *tok_pkg = strtok_r(p, " \t\r\n", &savep);
        char *tok_uid = strtok_r(NULL, " \t\r\n", &savep);
        char *tok_dbg = strtok_r(NULL, " \t\r\n", &savep);
        char *tok_dir = strtok_r(NULL, " \t\r\n", &savep);
        (void)tok_uid;
        (void)tok_dbg;
        if (!tok_pkg || !tok_dir || !is_valid_disk_pkg(tok_pkg)) continue;
        if (tok_dir[0] != '/') continue;
        int idx = -1;
        for (int i = 0; i < cnt; i++) {
            if (strcmp(map[i].pkg, tok_pkg) == 0) { idx = i; break; }
        }
        if (idx < 0) {
            if (cnt >= max_n) continue;
            idx = cnt++;
            snprintf(map[idx].pkg, sizeof(map[idx].pkg), "%s", tok_pkg);
            snprintf(map[idx].data_dir, sizeof(map[idx].data_dir), "%s", tok_dir);
        } else if (strncmp(tok_dir, "/data/", 6) == 0 && strncmp(map[idx].data_dir, "/data/", 6) != 0) {
            snprintf(map[idx].data_dir, sizeof(map[idx].data_dir), "%s", tok_dir);
        }
    }
    fclose(f);
    return cnt;
}

typedef struct {
    DiskApp *arr;
    char (*apk_paths)[PATH_MAX];
    const PkgDataMap *pmap;
    int pmap_cnt;
    int cnt;
    const char *ext_root;
    pthread_mutex_t mu;
    int next_idx;
} DiskScanCtx;

static void scan_one_disk_app(DiskScanCtx *ctx, int idx) {
    DiskApp *a = &ctx->arr[idx];
    if (!a->pkg[0]) return;
    const char *apk_path = ctx->apk_paths ? ctx->apk_paths[idx] : "";
    if (apk_path[0] == '/') {
        if (strncmp(apk_path, "/data/app/", 10) == 0) {
            char apk_dir[PATH_MAX];
            snprintf(apk_dir, sizeof(apk_dir), "%s", apk_path);
            char *sl = strrchr(apk_dir, '/');
            if (sl && sl > apk_dir + 10) {
                *sl = '\0';
                a->app_b = sum_path_fast(apk_dir, 30000);
            } else {
                struct stat ast;
                if (lstat(apk_path, &ast) == 0 && S_ISREG(ast.st_mode)) {
                    a->app_b = (unsigned long long)ast.st_size;
                }
            }
        } else {
            struct stat ast;
            if (lstat(apk_path, &ast) == 0 && S_ISREG(ast.st_mode)) {
                a->app_b = (unsigned long long)ast.st_size;
            }
        }
    }

    const char *mapped_dir = NULL;
    if (ctx->pmap) {
        for (int j = 0; j < ctx->pmap_cnt; j++) {
            if (strcmp(ctx->pmap[j].pkg, a->pkg) == 0) {
                mapped_dir = ctx->pmap[j].data_dir;
                break;
            }
        }
    }

    int budget = 250000;
    char ce_dir[PATH_MAX];
    if (mapped_dir && mapped_dir[0] == '/') {
        snprintf(ce_dir, sizeof(ce_dir), "%s", mapped_dir);
    } else {
        snprintf(ce_dir, sizeof(ce_dir), "/data/user/0/%s", a->pkg);
    }
    scan_app_data_path(ce_dir, 0, &a->data_b, &a->cache_b, &budget);

    char de_dir[PATH_MAX];
    snprintf(de_dir, sizeof(de_dir), "/data/user_de/0/%s", a->pkg);
    if (strcmp(de_dir, ce_dir) != 0) {
        scan_app_data_path(de_dir, 0, &a->data_b, &a->cache_b, &budget);
    }

    char ext_data[PATH_MAX];
    snprintf(ext_data, sizeof(ext_data), "%s/Android/data/%s", ctx->ext_root, a->pkg);
    if (scan_app_data_path(ext_data, 0, &a->data_b, &a->cache_b, &budget)) {
        a->has_ext_data = 1;
    }

    char ext_obb[PATH_MAX];
    snprintf(ext_obb, sizeof(ext_obb), "%s/Android/obb/%s", ctx->ext_root, a->pkg);
    scan_app_data_path(ext_obb, 0, &a->data_b, &a->cache_b, &budget);
}

static void *disk_scan_worker(void *arg) {
    DiskScanCtx *ctx = (DiskScanCtx *)arg;
    set_thread_bg_prio();
    for (;;) {
        pthread_mutex_lock(&ctx->mu);
        int idx = ctx->next_idx++;
        pthread_mutex_unlock(&ctx->mu);
        if (idx >= ctx->cnt) break;
        scan_one_disk_app(ctx, idx);
    }
    return NULL;
}

static int parse_diskstats_apps(DiskApp **out_arr) {
    DiskApp *arr = calloc(MAX_DISK_APPS, sizeof(DiskApp));
    if (!arr) return 0;
    for (int i = 0; i < MAX_DISK_APPS; i++) arr[i].unused_days = -1;
    PkgDataMap *pmap = calloc(MAX_DISK_APPS, sizeof(PkgDataMap));
    int pmap_cnt = pmap ? load_pkg_data_map(pmap, MAX_DISK_APPS) : 0;
    char (*apk_paths)[PATH_MAX] = calloc(MAX_DISK_APPS, sizeof(*apk_paths));
    int cnt = 0;

    char root[PATH_MAX];
    get_sdcard_root(root);
    char ext_root[PATH_MAX];
    if (access("/data/media/0/Android/data", F_OK) == 0) {
        snprintf(ext_root, sizeof(ext_root), "/data/media/0");
    } else {
        snprintf(ext_root, sizeof(ext_root), "%s", root);
    }

    {
        DynBuf pf;
        db_init(&pf, 32768);
        char *pargv[] = {"pm", "list", "packages", "-f", NULL};
        if (run_exec_capture_timeout("/system/bin/pm", pargv, &pf, 15) == 0 && pf.data) {
            for (char *line = pf.data; line && *line;) {
                char *nl = strchr(line, '\n');
                if (nl) *nl = '\0';
                char *p = line;
                if (strncmp(p, "package:", 8) == 0) p += 8;
                size_t l = strlen(p);
                while (l > 0 && (p[l - 1] == '\r' || p[l - 1] == ' ')) p[--l] = '\0';
                char *eq = strrchr(p, '=');
                if (eq && eq > p) {
                    *eq = '\0';
                    const char *apk_path = p;
                    const char *pkg = eq + 1;
                    if (is_valid_disk_pkg(pkg) && cnt < MAX_DISK_APPS &&
                        find_diskapp_idx(arr, cnt, pkg) < 0) {
                        int idx = cnt++;
                        snprintf(arr[idx].pkg, sizeof(arr[idx].pkg), "%s", pkg);
                        if (apk_paths) {
                            snprintf(apk_paths[idx], sizeof(apk_paths[idx]), "%s", apk_path);
                        }
                    }
                }
                line = nl ? (nl + 1) : NULL;
            }
        }
        db_free(&pf);
    }

    if (cnt == 0 && pmap && pmap_cnt > 0) {
        for (int i = 0; i < pmap_cnt && cnt < MAX_DISK_APPS; i++) {
            snprintf(arr[cnt].pkg, sizeof(arr[cnt].pkg), "%s", pmap[i].pkg);
            cnt++;
        }
    }

    if (cnt > 0) {
        DiskScanCtx ctx;
        memset(&ctx, 0, sizeof(ctx));
        ctx.arr = arr;
        ctx.apk_paths = apk_paths;
        ctx.pmap = pmap;
        ctx.pmap_cnt = pmap_cnt;
        ctx.cnt = cnt;
        ctx.ext_root = ext_root;
        pthread_mutex_init(&ctx.mu, NULL);
        ctx.next_idx = 0;

        int nthreads = (cnt < 6) ? cnt : 6;
        pthread_t tids[6];
        int spawned = 0;
        for (int t = 0; t < nthreads; t++) {
            if (pthread_create(&tids[spawned], NULL, disk_scan_worker, &ctx) == 0) {
                spawned++;
            }
        }
        if (spawned == 0) {
            disk_scan_worker(&ctx);
        } else {
            for (int t = 0; t < spawned; t++) {
                pthread_join(tids[t], NULL);
            }
        }
        pthread_mutex_destroy(&ctx.mu);
    }
    free(apk_paths);
    free(pmap);

    {
        DynBuf u3;
        db_init(&u3, 4096);
        char *u3argv[] = {"pm", "list", "packages", "-3", NULL};
        if (run_exec_capture_timeout("/system/bin/pm", u3argv, &u3, 15) == 0 && u3.data) {
            for (char *p = u3.data; p && *p;) {
                char *nl = strchr(p, '\n');
                if (nl) *nl = '\0';
                if (strncmp(p, "package:", 8) == 0) p += 8;
                size_t l = strlen(p);
                while (l > 0 && (p[l - 1] == '\r' || p[l - 1] == ' ')) p[--l] = '\0';
                int idx = find_diskapp_idx(arr, cnt, p);
                if (idx >= 0) arr[idx].user_app = 1;
                p = nl ? (nl + 1) : NULL;
            }
        }
        db_free(&u3);
    }

    {
        DynBuf ud;
        db_init(&ud, 2048);
        char *udargv[] = {"pm", "list", "packages", "-d", NULL};
        if (run_exec_capture_timeout("/system/bin/pm", udargv, &ud, 15) == 0 && ud.data) {
            for (char *p = ud.data; p && *p;) {
                char *nl = strchr(p, '\n');
                if (nl) *nl = '\0';
                if (strncmp(p, "package:", 8) == 0) p += 8;
                size_t l = strlen(p);
                while (l > 0 && (p[l - 1] == '\r' || p[l - 1] == ' ')) p[--l] = '\0';
                int idx = find_diskapp_idx(arr, cnt, p);
                if (idx >= 0) arr[idx].disabled = 1;
                p = nl ? (nl + 1) : NULL;
            }
        }
        db_free(&ud);
    }

    time_t now = time(NULL);
    {
        DynBuf us;
        db_init(&us, 65536);
        char *usargv[] = {"dumpsys", "usagestats", NULL};
        if (run_exec_capture_timeout("/system/bin/dumpsys", usargv, &us, 20) == 0 && us.data) {
            for (char *line = us.data; line && *line;) {
                char *nl = strchr(line, '\n');
                if (nl) *nl = '\0';
                char *pp = strstr(line, "package=");
                char *lt = strstr(line, "lastTimeUsed=\"");
                if (pp && lt) {
                    pp += 8;
                    char pkg[128] = {0};
                    size_t pi = 0;
                    while (pp[pi] && !isspace((unsigned char)pp[pi]) && pi + 1 < sizeof(pkg)) {
                        pkg[pi] = pp[pi];
                        pi++;
                    }
                    pkg[pi] = '\0';
                    int yr = 0, mo = 0, dy = 0, hr = 0, mn = 0, sc = 0;
                    if (sscanf(lt + 14, "%d-%d-%d %d:%d:%d", &yr, &mo, &dy, &hr, &mn, &sc) == 6 && yr >= 2020) {
                        int idx = find_diskapp_idx(arr, cnt, pkg);
                        if (idx >= 0) {
                            struct tm tmv;
                            memset(&tmv, 0, sizeof(tmv));
                            tmv.tm_year = yr - 1900;
                            tmv.tm_mon = mo - 1;
                            tmv.tm_mday = dy;
                            tmv.tm_hour = hr;
                            tmv.tm_min = mn;
                            tmv.tm_sec = sc;
                            tmv.tm_isdst = -1;
                            time_t lut = mktime(&tmv);
                            if (lut > 0) {
                                int days = (now > lut) ? (int)((now - lut) / 86400) : 0;
                                if (arr[idx].unused_days < 0 || days < arr[idx].unused_days) {
                                    arr[idx].unused_days = days;
                                }
                            }
                        }
                    }
                }
                line = nl ? (nl + 1) : NULL;
            }
        }
        db_free(&us);
    }

    for (int i = 0; i < cnt; i++) {
        arr[i].total_b = arr[i].app_b + arr[i].data_b + arr[i].cache_b;
        if (!arr[i].has_ext_data) {
            char ed[PATH_MAX];
            snprintf(ed, sizeof(ed), "%s/Android/data/%s", root, arr[i].pkg);
            if (access(ed, F_OK) == 0) arr[i].has_ext_data = 1;
        }
    }

    *out_arr = arr;
    return cnt;
}

static void handle_api_storage_apps(int force, DynBuf *resp) {
    time_t now = time(NULL);
    if (!force) {
        size_t clen = 0;
        char *cached = cache_get_copy(&g_cache_stor_apps, now, &clen);
        if (cached) {
            db_append_n(resp, cached, clen);
            free(cached);
            return;
        }
    }

    DiskApp *apps = NULL;
    int cnt = parse_diskstats_apps(&apps);
    if (!apps) {
        db_append(resp, "{\"ok\":false,\"err\":\"oom\"}");
        return;
    }
    if (cnt > 1) qsort(apps, (size_t)cnt, sizeof(DiskApp), cmp_diskapp_total_desc);

    char root[PATH_MAX];
    get_sdcard_root(root);
    unsigned long long sum_tot = 0ULL, sum_cache = 0ULL;
    for (int i = 0; i < cnt; i++) {
        if (!apps[i].pkg[0]) continue;
        sum_tot += apps[i].total_b;
        sum_cache += apps[i].cache_b;
    }

    db_printf(resp, "{\"ok\":true,\"total_bytes\":%llu,\"total_cache_bytes\":%llu,\"apps\":[",
              sum_tot, sum_cache);
    int emitted = 0;
    for (int i = 0; i < cnt && emitted < 250; i++) {
        if (!apps[i].pkg[0] || (apps[i].total_b == 0 && apps[i].cache_b == 0)) continue;
        if (emitted > 0) db_append_n(resp, ",", 1);
        db_append(resp, "{\"pkg\":");
        db_append_json_str(resp, apps[i].pkg);
        db_printf(resp, ",\"app_bytes\":%llu,\"data_bytes\":%llu,\"cache_bytes\":%llu,"
                  "\"total_bytes\":%llu,\"user_app\":%s,\"disabled\":%s,\"unused_days\":%d,\"ext_data_path\":",
                  apps[i].app_b, apps[i].data_b, apps[i].cache_b, apps[i].total_b,
                  apps[i].user_app ? "true" : "false",
                  apps[i].disabled ? "true" : "false",
                  apps[i].unused_days);
        if (apps[i].has_ext_data) {
            char ed[PATH_MAX];
            snprintf(ed, sizeof(ed), "%s/Android/data/%s", root, apps[i].pkg);
            db_append_json_str(resp, ed);
        } else {
            db_append(resp, "\"\"");
        }
        db_append(resp, "}");
        emitted++;
    }
    db_printf(resp, "],\"count\":%d}", emitted);
    free(apps);
    cache_put_copy(&g_cache_stor_apps, resp->data, resp->len, now);
}

#define MAX_CLEAN_ITEMS 256
#define MAX_DUP_CANDS 10000

typedef struct {
    char *path;
    char name[256];
    unsigned long long size;
    long long mtime;
    dev_t dev;
    ino_t ino;
    int in_dl;
    uint64_t qhash;
    uint64_t fhash;
    int has_fhash;
} DupCand;

static int cmp_dupcand_sz_mt(const void *a, const void *b) {
    const DupCand *da = (const DupCand *)a;
    const DupCand *db = (const DupCand *)b;
    if (da->size > db->size) return -1;
    if (da->size < db->size) return 1;
    /* Keep non-Download originals (e.g. DCIM/Documents) before Download copies, then older mtime first */
    if (da->in_dl != db->in_dl) return da->in_dl ? 1 : -1;
    if (da->mtime < db->mtime) return -1;
    if (da->mtime > db->mtime) return 1;
    return strcmp(da->path, db->path);
}

static uint64_t hash_file_quick_fnv(const char *path, unsigned long long sz) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0ULL;
    uint64_t h = 14695981039346656037ULL;
    unsigned char buf[16384];
    ssize_t r = read(fd, buf, sizeof(buf));
    if (r > 0) h = fnv1a64_bytes(h, buf, (size_t)r);
    if (sz > 49152ULL) {
        if (lseek(fd, (off_t)(sz / 2ULL - 8192ULL), SEEK_SET) >= 0) {
            r = read(fd, buf, sizeof(buf));
            if (r > 0) h = fnv1a64_bytes(h, buf, (size_t)r);
        }
    }
    if (sz > 32768ULL) {
        if (lseek(fd, (off_t)(sz - 16384ULL), SEEK_SET) >= 0) {
            r = read(fd, buf, sizeof(buf));
            if (r > 0) h = fnv1a64_bytes(h, buf, (size_t)r);
        }
    }
    close(fd);
    return h;
}

static uint64_t hash_file_full_fnv(const char *path) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0ULL;
    uint64_t h = 14695981039346656037ULL;
    unsigned char buf[32768];
    ssize_t r;
    while ((r = read(fd, buf, sizeof(buf))) != 0) {
        if (r < 0) {
            if (errno == EINTR) continue;
            break;
        }
        h = fnv1a64_bytes(h, buf, (size_t)r);
    }
    close(fd);
    return h;
}

static ssize_t read_full_chunk(int fd, unsigned char *buf, size_t len) {
    size_t got = 0;
    while (got < len) {
        ssize_t r = read(fd, buf + got, len - got);
        if (r > 0) {
            got += (size_t)r;
        } else if (r == 0) {
            break;
        } else {
            if (errno == EINTR) continue;
            return -1;
        }
    }
    return (ssize_t)got;
}

static int cmp_files_exact(const char *p1, const char *p2) {
    int fd1 = open(p1, O_RDONLY);
    if (fd1 < 0) return 0;
    int fd2 = open(p2, O_RDONLY);
    if (fd2 < 0) { close(fd1); return 0; }
    unsigned char b1[16384], b2[16384];
    int same = 1;
    while (1) {
        ssize_t r1 = read_full_chunk(fd1, b1, sizeof(b1));
        ssize_t r2 = read_full_chunk(fd2, b2, sizeof(b2));
        if (r1 != r2 || (r1 < 0) || (r1 > 0 && memcmp(b1, b2, (size_t)r1) != 0)) {
            same = 0;
            break;
        }
        if (r1 == 0) break;
    }
    close(fd1);
    close(fd2);
    return same;
}

static int is_temp_junk_name(const char *name) {
    if (!name || !name[0]) return 0;
    if (strcasecmp(name, "Thumbs.db") == 0 || strcasecmp(name, "desktop.ini") == 0) return 1;
    const char *dot = strrchr(name, '.');
    if (!dot || !dot[1]) return 0;
    static const char *const exts[] = {"tmp", "temp", "chk", "crdownload", "part", NULL};
    return ext_in_list(dot + 1, exts);
}

static int is_std_android_topdir(const char *name) {
    if (!name || !name[0]) return 1;
    static const char *const std_dirs[] = {
        "Android", ".flow_trash", "DCIM", "Download", "Documents", "Pictures",
        "Movies", "Music", "Alarms", "Notifications", "Ringtones",
        "Podcasts", "Audiobooks", "Recordings", NULL
    };
    for (int i = 0; std_dirs[i]; i++) {
        if (strcmp(name, std_dirs[i]) == 0) return 1;
    }
    return 0;
}

typedef struct {
    time_t now_ts;
    FileItem empty_dirs[MAX_CLEAN_ITEMS];
    int empty_cnt;
    FileItem temp_logs[MAX_CLEAN_ITEMS];
    int temp_cnt;
    unsigned long long temp_b;
    FileItem thumbs[32];
    int thumb_cnt;
    unsigned long long thumb_b;
    FileItem crashes[128];
    int crash_cnt;
    unsigned long long crash_b;
    DupCand *dups;
    int dup_cnt;
} CleanWalkState;

static int is_dup_allowed_ext(const char *name) {
    if (!name || !name[0]) return 0;
    const char *dot = strrchr(name, '.');
    if (!dot || !dot[1]) return 0;
    const char *ext = dot + 1;
    static const char *const allowed[] = {
        "jpg", "jpeg", "png", "webp", "gif", "heic", "heif", "bmp", "dng",
        "mp4", "mkv", "mov", "avi", "webm", "m4v", "3gp", "flv",
        "mp3", "flac", "wav", "m4a", "aac", "ogg", "opus", "wma",
        "pdf", "doc", "docx", "xls", "xlsx", "ppt", "pptx", "epub", "cbz", "cbr", "txt", "csv",
        "zip", "rar", "7z", "tar", "gz",
        "apk", "apks", "xapk", "apkm",
        NULL
    };
    for (int i = 0; allowed[i]; i++) {
        if (strcasecmp(ext, allowed[i]) == 0) return 1;
    }
    return 0;
}

static int is_dup_skip_dir(const char *name) {
    if (!name || !name[0]) return 1;
    if (name[0] == '.') return 1;
    static const char *const skip_dirs[] = {
        "Joiplay", "renpy", "RPGM", "PPSSPP", "PSP", "RetroArch",
        "Dolphin", "Citra", "Yuzu", "AetherSX2", "NetherSX2", "Winlator", "Mobox",
        "TWRP", "OrangeFox", "SwiftBackup", "NeoBackup", "TitaniumBackup", "Migrate",
        "Termux", "node_modules", NULL
    };
    for (int i = 0; skip_dirs[i]; i++) {
        if (strcasecmp(name, skip_dirs[i]) == 0) return 1;
    }
    return 0;
}

static void walk_clean_tree(const char *dir, const char *vroot, int depth, int in_dl, int skip_dup,
                            int *walk_budget, CleanWalkState *st_out) {
    if (depth > 6 || !walk_budget || *walk_budget <= 0) return;
    DIR *d = opendir(dir);
    if (!d) return;
    int child_total = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        child_total++;
        if ((*walk_budget)-- <= 0) break;
        if (strcmp(de->d_name, ".flow_trash") == 0) continue;
        char full[PATH_MAX];
        if (strlen(dir) + 1 + strlen(de->d_name) >= sizeof(full)) continue;
        snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);

        struct stat st;
        if (lstat(full, &st) != 0 || S_ISLNK(st.st_mode)) continue;
        if (S_ISDIR(st.st_mode)) {
            if (depth == 0 && strcmp(de->d_name, "Android") == 0) continue;
            if (strcmp(de->d_name, ".thumbnails") == 0) {
                int budget = 5000;
                unsigned long long tsz = calc_dir_size_bounded(full, vroot, 0, &budget, 1);
                if (tsz > 0 && st_out->thumb_cnt < 32) {
                    char *pd = strdup(full);
                    if (pd) {
                        FileItem *it = &st_out->thumbs[st_out->thumb_cnt++];
                        memset(it, 0, sizeof(*it));
                        snprintf(it->name, sizeof(it->name), "%.255s", full + strlen(vroot));
                        it->path = pd;
                        it->is_dir = 1;
                        it->size = tsz;
                        it->mtime = (long long)st.st_mtime;
                        st_out->thumb_b += tsz;
                    }
                }
                continue;
            }
            if (de->d_name[0] == '.') continue;
            int child_dl = in_dl || (depth == 0 && strcasecmp(de->d_name, "Download") == 0);
            int child_skip_dup = skip_dup || is_dup_skip_dir(de->d_name);
            walk_clean_tree(full, vroot, depth + 1, child_dl, child_skip_dup, walk_budget, st_out);
        } else if (S_ISREG(st.st_mode)) {
            if (de->d_name[0] == '.') continue;
            unsigned long long fsz = (unsigned long long)st.st_size;
            if (is_temp_junk_name(de->d_name) && st_out->temp_cnt < MAX_CLEAN_ITEMS) {
                int age_ok = (strcasecmp(de->d_name, "Thumbs.db") == 0 ||
                              strcasecmp(de->d_name, "desktop.ini") == 0 ||
                              (st_out->now_ts > (time_t)st.st_mtime &&
                               (long long)(st_out->now_ts - (time_t)st.st_mtime) >= 86400LL));
                if (age_ok) {
                    char *pd = strdup(full);
                    if (pd) {
                        FileItem *it = &st_out->temp_logs[st_out->temp_cnt++];
                        memset(it, 0, sizeof(*it));
                        snprintf(it->name, sizeof(it->name), "%.255s", de->d_name);
                        it->path = pd;
                        it->size = fsz;
                        it->mtime = (long long)st.st_mtime;
                        st_out->temp_b += fsz;
                    }
                }
            }
            if (!skip_dup && is_dup_allowed_ext(de->d_name) &&
                fsz >= 65536ULL && st_out->dups && st_out->dup_cnt < MAX_DUP_CANDS) {
                char *pd = strdup(full);
                if (pd) {
                    DupCand *dc = &st_out->dups[st_out->dup_cnt++];
                    memset(dc, 0, sizeof(*dc));
                    dc->path = pd;
                    snprintf(dc->name, sizeof(dc->name), "%.255s", de->d_name);
                    dc->size = fsz;
                    dc->mtime = (long long)st.st_mtime;
                    dc->dev = st.st_dev;
                    dc->ino = st.st_ino;
                    dc->in_dl = in_dl;
                }
            }
        }
    }
    closedir(d);
    if (child_total == 0 && depth >= 1 && st_out->empty_cnt < MAX_CLEAN_ITEMS) {
        const char *bn = strrchr(dir, '/');
        bn = bn ? (bn + 1) : dir;
        if (bn[0] != '.' && !(depth == 1 && is_std_android_topdir(bn))) {
            char *pd = strdup(dir);
            if (pd) {
                FileItem *it = &st_out->empty_dirs[st_out->empty_cnt++];
                memset(it, 0, sizeof(*it));
                snprintf(it->name, sizeof(it->name), "%.255s", dir + strlen(vroot));
                it->path = pd;
                it->is_dir = 1;
            }
        }
    }
}

static void collect_crash_dir(const char *cdir, CleanWalkState *st_out) {
    DIR *d = opendir(cdir);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) != NULL && st_out->crash_cnt < 128) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        char full[PATH_MAX];
        if (snprintf(full, sizeof(full), "%s/%s", cdir, de->d_name) >= (int)sizeof(full)) continue;
        struct stat st;
        if (lstat(full, &st) != 0 || !S_ISREG(st.st_mode)) continue;
        char *pd = strdup(full);
        if (!pd) continue;
        FileItem *it = &st_out->crashes[st_out->crash_cnt++];
        memset(it, 0, sizeof(*it));
        snprintf(it->name, sizeof(it->name), "%.255s", de->d_name);
        it->path = pd;
        it->size = (unsigned long long)st.st_size;
        it->mtime = (long long)st.st_mtime;
        st_out->crash_b += it->size;
    }
    closedir(d);
}

static int is_corpse_safe_name(const char *pkg) {
    if (!pkg || pkg[0] == '.' || !strchr(pkg, '.') || !is_valid_pkg_name(pkg)) return 0;
    if (strcmp(pkg, "android") == 0 ||
        strncmp(pkg, "com.android.", 12) == 0 ||
        strncmp(pkg, "com.google.android.", 19) == 0) return 0;
    return 1;
}

static int is_protected_corpse_media_pkg(const char *pkg) {
    if (!pkg || !pkg[0]) return 1;
    static const char *const keep_media[] = {
        "com.whatsapp",
        "com.whatsapp.w4b",
        "org.telegram.messenger",
        "org.telegram.messenger.web",
        "tw.nekomimi.nekogram",
        "xyz.nextalone.nagram",
        NULL
    };
    for (int i = 0; keep_media[i]; i++) {
        if (strcmp(pkg, keep_media[i]) == 0) return 1;
    }
    return 0;
}

static int is_std_top_level_dir_path(const char *clean_path, const StorageVol *vols, int nvols) {
    for (int i = 0; i < nvols; i++) {
        size_t vlen = strlen(vols[i].path);
        if (strncmp(clean_path, vols[i].path, vlen) == 0 && clean_path[vlen] == '/' &&
            clean_path[vlen + 1] != '\0' && strchr(clean_path + vlen + 1, '/') == NULL) {
            return is_std_android_topdir(clean_path + vlen + 1);
        }
    }
    return 0;
}

static int is_dir_truly_empty(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return 0;
    int empty = 1;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        empty = 0;
        break;
    }
    closedir(d);
    return empty;
}

static int load_all_installed_pkgs(char ***out_pkgs, int *out_cnt) {
    *out_pkgs = NULL;
    *out_cnt = 0;
    int cap = 1024;
    int cnt = 0;
    int oom = 0;
    char **pkgs = calloc((size_t)cap, sizeof(char *));
    if (!pkgs) return -1;

    FILE *pf = fopen("/data/system/packages.list", "r");
    if (pf) {
        char buf[512];
        while (fgets(buf, sizeof(buf), pf)) {
            char *p = buf;
            while (*p == ' ' || *p == '\t') p++;
            char *end = p;
            while (*end && *end != ' ' && *end != '\t' && *end != '\r' && *end != '\n') end++;
            *end = '\0';
            if (p[0] && append_pkg_list_item(&pkgs, &cnt, &cap, p) != 0) {
                oom = 1;
                break;
            }
        }
        fclose(pf);
    }

    if (!oom) {
        DynBuf pm_out;
        db_init(&pm_out, 8192);
        char *pm_argv[] = {"pm", "list", "packages", "-a", "-u", NULL};
        if (run_exec_capture_timeout("/system/bin/pm", pm_argv, &pm_out, 20) == 0 && pm_out.data) {
            for (char *p = pm_out.data; p && *p;) {
                char *nl = strchr(p, '\n');
                if (nl) *nl = '\0';
                if (strncmp(p, "package:", 8) == 0) p += 8;
                size_t l = strlen(p);
                while (l > 0 && (p[l - 1] == '\r' || p[l - 1] == ' ')) p[--l] = '\0';
                if (p[0] && append_pkg_list_item(&pkgs, &cnt, &cap, p) != 0) {
                    oom = 1;
                    break;
                }
                p = nl ? (nl + 1) : NULL;
            }
        }
        db_free(&pm_out);
    }

    if (oom || cnt < 20) {
        free_pkg_list(pkgs, cnt);
        return -1;
    }

    cnt = sort_dedup_pkg_list(pkgs, cnt);
    *out_pkgs = pkgs;
    *out_cnt = cnt;
    return 0;
}

static void emit_fileitem_array(DynBuf *resp, FileItem *items, int n, int include_dir) {
    db_append(resp, "[");
    for (int i = 0; i < n; i++) {
        if (i > 0) db_append_n(resp, ",", 1);
        db_append(resp, "{\"name\":");
        db_append_json_str(resp, items[i].name);
        db_append(resp, ",\"path\":");
        db_append_json_str(resp, items[i].path);
        if (include_dir) {
            db_printf(resp, ",\"is_dir\":%s,\"size\":%llu,\"mtime\":%lld}",
                      items[i].is_dir ? "true" : "false", items[i].size, items[i].mtime);
        } else {
            db_printf(resp, ",\"size\":%llu,\"mtime\":%lld}", items[i].size, items[i].mtime);
        }
        free(items[i].path);
        items[i].path = NULL;
    }
    db_append(resp, "]");
}

typedef struct {
    char pkg[MAX_PKG_LEN];
    unsigned long long cache_b;
} RealCacheItem;

static int cmp_realcache_desc(const void *a, const void *b) {
    const RealCacheItem *ca = (const RealCacheItem *)a;
    const RealCacheItem *cb = (const RealCacheItem *)b;
    if (cb->cache_b > ca->cache_b) return 1;
    if (cb->cache_b < ca->cache_b) return -1;
    return strcmp(ca->pkg, cb->pkg);
}

static int is_cache_skip_pkg(const char *pkg);

static int scan_real_app_caches_native(const StorageVol *vols, int nvols,
                                       RealCacheItem **out_items, int *out_cnt,
                                       unsigned long long *out_tot) {
    *out_items = NULL;
    *out_cnt = 0;
    *out_tot = 0ULL;

    const int cap = 1024;
    RealCacheItem *arr = calloc((size_t)cap, sizeof(RealCacheItem));
    if (!arr) return -1;
    int cnt = 0;

    char **run_pkgs = NULL;
    int run_cnt = 0;
    load_running_pkgs_proc(&run_pkgs, &run_cnt);

    char scan_roots[MAX_STOR_VOLS + 2][PATH_MAX];
    int check_code[MAX_STOR_VOLS + 2];
    int nroots = 0;
    snprintf(scan_roots[nroots], PATH_MAX, "/data/user/0");
    check_code[nroots++] = 1;
    snprintf(scan_roots[nroots], PATH_MAX, "/data/user_de/0");
    check_code[nroots++] = 1;
    for (int v = 0; v < nvols && nroots < MAX_STOR_VOLS + 2; v++) {
        snprintf(scan_roots[nroots], PATH_MAX, "%s/Android/data", vols[v].path);
        check_code[nroots++] = 0;
    }

    for (int r = 0; r < nroots; r++) {
        DIR *rd = opendir(scan_roots[r]);
        if (!rd) continue;
        struct dirent *de;
        while ((de = readdir(rd)) != NULL) {
            if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
            if (is_cache_skip_pkg(de->d_name) || !is_valid_pkg_name(de->d_name)) continue;
            char appd[PATH_MAX];
            if (strlen(scan_roots[r]) + 1 + strlen(de->d_name) >= sizeof(appd)) continue;
            snprintf(appd, sizeof(appd), "%s/%s", scan_roots[r], de->d_name);
            struct stat st;
            if (lstat(appd, &st) != 0 || !S_ISDIR(st.st_mode) || S_ISLNK(st.st_mode)) continue;

            const char *kp = de->d_name;
            int is_run = (run_cnt > 0 && run_pkgs &&
                          bsearch(&kp, run_pkgs, (size_t)run_cnt, sizeof(char *), cmp_str_ptr) != NULL);

            unsigned long long sz = 0ULL;
            char cd[PATH_MAX];
            if (snprintf(cd, sizeof(cd), "%s/cache", appd) < (int)sizeof(cd) &&
                lstat(cd, &st) == 0 && S_ISDIR(st.st_mode)) {
                int bgt = 4000;
                sz += calc_dir_size_bounded(cd, appd, 0, &bgt, 1);
            }
            if (check_code[r] && !is_run &&
                snprintf(cd, sizeof(cd), "%s/code_cache", appd) < (int)sizeof(cd) &&
                lstat(cd, &st) == 0 && S_ISDIR(st.st_mode)) {
                int bgt = 4000;
                sz += calc_dir_size_bounded(cd, appd, 0, &bgt, 1);
            }
            if (sz == 0ULL) continue;

            int found = -1;
            for (int k = 0; k < cnt; k++) {
                if (strcmp(arr[k].pkg, de->d_name) == 0) {
                    found = k;
                    break;
                }
            }
            if (found >= 0) {
                arr[found].cache_b += sz;
            } else if (cnt < cap) {
                snprintf(arr[cnt].pkg, sizeof(arr[cnt].pkg), "%.127s", de->d_name);
                arr[cnt].cache_b = sz;
                cnt++;
            }
        }
        closedir(rd);
    }
    free_pkg_list(run_pkgs, run_cnt);

    int filtered = 0;
    unsigned long long tot = 0ULL;
    for (int i = 0; i < cnt; i++) {
        if (arr[i].cache_b >= 102400ULL) {
            if (filtered != i) arr[filtered] = arr[i];
            tot += arr[filtered].cache_b;
            filtered++;
        }
    }
    if (filtered > 1) {
        qsort(arr, (size_t)filtered, sizeof(RealCacheItem), cmp_realcache_desc);
    }
    *out_items = arr;
    *out_cnt = filtered;
    *out_tot = tot;
    return 0;
}

static void handle_api_clean_scan(int force, DynBuf *resp) {
    time_t now = time(NULL);
    if (!force) {
        size_t clen = 0;
        char *cached = cache_get_copy(&g_cache_clean_scan, now, &clen);
        if (cached) {
            db_append_n(resp, cached, clen);
            free(cached);
            return;
        }
    }

    StorageVol vols[MAX_STOR_VOLS];
    int nvols = discover_storage_volumes(vols);

    /* Real on-disk AppCleaner caches (matching native_clear_app_cache 1:1) */
    RealCacheItem *rc_items = NULL;
    int rc_cnt = 0;
    unsigned long long cache_tot = 0ULL;
    scan_real_app_caches_native(vols, nvols, &rc_items, &rc_cnt, &cache_tot);

    /* Keep diskstats only for Unused Apps (>= 30d) */
    DiskApp *apps = NULL;
    int app_cnt = parse_diskstats_apps(&apps);

    /* 1. CorpseFinder */
    char **inst_pkgs = NULL;
    int inst_n = 0;
    int inst_ok = (load_all_installed_pkgs(&inst_pkgs, &inst_n) == 0);

    FileItem *corpses = calloc(128, sizeof(FileItem));
    int corpse_cnt = 0;
    unsigned long long corpse_tot = 0ULL;
    if (corpses && inst_ok && inst_pkgs && inst_n >= 20) {
        static const char *const subdirs[] = {"Android/data", "Android/obb", "Android/media", NULL};
        for (int v = 0; v < nvols && corpse_cnt < 128; v++) {
            for (int s = 0; subdirs[s] && corpse_cnt < 128; s++) {
                char base_d[PATH_MAX];
                snprintf(base_d, sizeof(base_d), "%s/%s", vols[v].path, subdirs[s]);
                DIR *d = opendir(base_d);
                if (!d) continue;
                struct dirent *de;
                while ((de = readdir(d)) != NULL && corpse_cnt < 128) {
                    if (!is_corpse_safe_name(de->d_name)) continue;
                    if (strcmp(subdirs[s], "Android/media") == 0 &&
                        is_protected_corpse_media_pkg(de->d_name)) continue;
                    const char *keyp = de->d_name;
                    if (bsearch(&keyp, inst_pkgs, (size_t)inst_n, sizeof(char *), cmp_str_ptr) != NULL) continue;
                    char full[PATH_MAX];
                    if (snprintf(full, sizeof(full), "%s/%s", base_d, de->d_name) >= (int)sizeof(full)) continue;
                    struct stat st;
                    if (lstat(full, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
                    int budget = 5000;
                    unsigned long long sz = calc_dir_size_bounded(full, vols[v].path, 0, &budget, 1);
                    char *pd = strdup(full);
                    if (pd) {
                        FileItem *it = &corpses[corpse_cnt++];
                        memset(it, 0, sizeof(*it));
                        snprintf(it->name, sizeof(it->name), "%.255s", de->d_name);
                        it->path = pd;
                        it->is_dir = 1;
                        it->size = sz;
                        it->mtime = (long long)st.st_mtime;
                        corpse_tot += sz;
                    }
                }
                closedir(d);
            }
        }
    }
    free_pkg_list(inst_pkgs, inst_n);

    /* 2. SystemCleaner + Deduplicator walk */
    CleanWalkState *ws = calloc(1, sizeof(CleanWalkState));
    if (ws) {
        ws->now_ts = now;
        ws->dups = calloc(MAX_DUP_CANDS, sizeof(DupCand));
        for (int v = 0; v < nvols; v++) {
            int wbudget = (v == 0) ? 5000 : 3500;
            walk_clean_tree(vols[v].path, vols[v].path, 0, 0, 0, &wbudget, ws);
        }
        collect_crash_dir("/data/anr", ws);
        collect_crash_dir("/data/tombstones", ws);
    }
    unsigned long long sys_tot = ws ? (ws->temp_b + ws->thumb_b + ws->crash_b) : 0ULL;

    /* 3. Deduplicator grouping */
    typedef struct {
        unsigned long long size;
        DupCand *keep;
        DupCand *copies[16];
        int ncopies;
    } DupGroup;
    DupGroup *dgroups = calloc(64, sizeof(DupGroup));
    int dgroup_n = 0;
    unsigned long long dup_tot = 0ULL;
    DupCand *dup_dl[64];
    int dup_dl_n = 0;
    unsigned long long dup_dl_b = 0ULL;

    if (ws && ws->dups && ws->dup_cnt > 1 && dgroups) {
        qsort(ws->dups, (size_t)ws->dup_cnt, sizeof(DupCand), cmp_dupcand_sz_mt);
        unsigned long long full_read_budget = 128ULL * 1024ULL * 1024ULL;
        int i = 0;
        while (i < ws->dup_cnt && dgroup_n < 64) {
            int j = i + 1;
            while (j < ws->dup_cnt && ws->dups[j].size == ws->dups[i].size) j++;
            if (j - i >= 2 && ws->dups[i].size <= 64ULL * 1024ULL * 1024ULL) {
                for (int k = i; k < j; k++) ws->dups[k].qhash = hash_file_quick_fnv(ws->dups[k].path, ws->dups[k].size);
                for (int k = i; k < j && dgroup_n < 64; k++) {
                    if (ws->dups[k].qhash == 0ULL) continue;
                    DupGroup grp;
                    memset(&grp, 0, sizeof(grp));
                    grp.size = ws->dups[k].size;
                    grp.keep = &ws->dups[k];
                    for (int m = k + 1; m < j && grp.ncopies < 16; m++) {
                        if (ws->dups[m].qhash != ws->dups[k].qhash) continue;
                        if (ws->dups[m].dev == ws->dups[k].dev && ws->dups[m].ino == ws->dups[k].ino) {
                            ws->dups[m].qhash = 0ULL;
                            continue;
                        }
                        if (full_read_budget < ws->dups[k].size * 2ULL) continue;
                        full_read_budget -= ws->dups[k].size * 2ULL;
                        if (!ws->dups[k].has_fhash) {
                            ws->dups[k].fhash = hash_file_full_fnv(ws->dups[k].path);
                            ws->dups[k].has_fhash = 1;
                        }
                        if (!ws->dups[m].has_fhash) {
                            ws->dups[m].fhash = hash_file_full_fnv(ws->dups[m].path);
                            ws->dups[m].has_fhash = 1;
                        }
                        if (ws->dups[k].fhash == ws->dups[m].fhash &&
                            cmp_files_exact(ws->dups[k].path, ws->dups[m].path)) {
                            grp.copies[grp.ncopies++] = &ws->dups[m];
                            dup_tot += ws->dups[m].size;
                            if (ws->dups[m].in_dl && dup_dl_n < 64) {
                                dup_dl[dup_dl_n++] = &ws->dups[m];
                                dup_dl_b += ws->dups[m].size;
                            }
                            ws->dups[m].qhash = 0ULL;
                        }
                    }
                    if (grp.ncopies > 0) dgroups[dgroup_n++] = grp;
                }
            }
            i = j;
        }
    }

    /* 4. Unused apps (>=30 days) */
    DiskApp unused[64];
    int unused_n = 0;
    unsigned long long unused_b = 0ULL;
    if (apps) {
        if (app_cnt > 1) qsort(apps, (size_t)app_cnt, sizeof(DiskApp), cmp_diskapp_total_desc);
        for (int i = 0; i < app_cnt && unused_n < 64; i++) {
            if (!apps[i].pkg[0] || !apps[i].user_app || apps[i].disabled || apps[i].unused_days < 30) continue;
            if (is_protected_pkg(apps[i].pkg, g_hw_ptr)) continue;
            unused[unused_n++] = apps[i];
            unused_b += apps[i].total_b;
        }
    }

    long long last_clean_ts = 0, last_clean_kb = 0;
    char lc_buf[64];
    if (read_file_str(CLEAN_LAST_PATH, lc_buf, sizeof(lc_buf)) == 0) {
        sscanf(lc_buf, "%lld|%lld", &last_clean_ts, &last_clean_kb);
    }

    unsigned long long safe_reclaim = cache_tot + sys_tot;
    unsigned long long total_reclaim = cache_tot + corpse_tot + sys_tot + dup_tot;
    db_printf(resp,
              "{\"ok\":true,\"ts\":%lld,\"safe_reclaim_bytes\":%llu,\"total_reclaim_bytes\":%llu,"
              "\"last_clean_ts\":%lld,\"last_clean_kb\":%lld,"
              "\"cache\":{\"bytes\":%llu,\"count\":%d,\"items\":[",
              (long long)now, safe_reclaim, total_reclaim, last_clean_ts, last_clean_kb, cache_tot, rc_cnt);
    if (rc_items) {
        int em = 0;
        for (int i = 0; i < rc_cnt && em < 80; i++) {
            if (em > 0) db_append_n(resp, ",", 1);
            db_append(resp, "{\"pkg\":");
            db_append_json_str(resp, rc_items[i].pkg);
            db_printf(resp, ",\"cache_bytes\":%llu}", rc_items[i].cache_b);
            em++;
        }
        free(rc_items);
    }

    db_printf(resp, "]},\"corpses\":{\"bytes\":%llu,\"count\":%d,\"items\":", corpse_tot, corpse_cnt);
    if (corpses) {
        emit_fileitem_array(resp, corpses, corpse_cnt, 0);
        free(corpses);
    } else {
        db_append(resp, "[]");
    }

    db_printf(resp, "},\"system\":{\"bytes\":%llu,\"count\":%d,\"groups\":{\"empty_dirs\":",
              sys_tot, ws ? (ws->empty_cnt + ws->temp_cnt + ws->thumb_cnt + ws->crash_cnt) : 0);
    if (ws) emit_fileitem_array(resp, ws->empty_dirs, ws->empty_cnt, 0);
    else db_append(resp, "[]");
    db_append(resp, ",\"temp_logs\":");
    if (ws) emit_fileitem_array(resp, ws->temp_logs, ws->temp_cnt, 0);
    else db_append(resp, "[]");
    db_append(resp, ",\"thumbnails\":");
    if (ws) emit_fileitem_array(resp, ws->thumbs, ws->thumb_cnt, 0);
    else db_append(resp, "[]");
    db_append(resp, ",\"crash_dumps\":");
    if (ws) emit_fileitem_array(resp, ws->crashes, ws->crash_cnt, 0);
    else db_append(resp, "[]");

    db_printf(resp, "}},\"dup_downloads\":{\"bytes\":%llu,\"count\":%d,\"items\":[", dup_dl_b, dup_dl_n);
    for (int i = 0; i < dup_dl_n; i++) {
        if (i > 0) db_append_n(resp, ",", 1);
        db_append(resp, "{\"name\":");
        db_append_json_str(resp, dup_dl[i]->name);
        db_append(resp, ",\"path\":");
        db_append_json_str(resp, dup_dl[i]->path);
        db_printf(resp, ",\"size\":%llu,\"mtime\":%lld}", dup_dl[i]->size, dup_dl[i]->mtime);
    }

    db_printf(resp, "]},\"duplicates\":{\"bytes\":%llu,\"group_count\":%d,\"groups\":[", dup_tot, dgroup_n);
    for (int i = 0; i < dgroup_n; i++) {
        if (i > 0) db_append_n(resp, ",", 1);
        db_printf(resp, "{\"size\":%llu,\"keep\":{\"name\":", dgroups[i].size);
        db_append_json_str(resp, dgroups[i].keep->name);
        db_append(resp, ",\"path\":");
        db_append_json_str(resp, dgroups[i].keep->path);
        db_printf(resp, ",\"mtime\":%lld},\"copies\":[", dgroups[i].keep->mtime);
        for (int k = 0; k < dgroups[i].ncopies; k++) {
            if (k > 0) db_append_n(resp, ",", 1);
            db_append(resp, "{\"name\":");
            db_append_json_str(resp, dgroups[i].copies[k]->name);
            db_append(resp, ",\"path\":");
            db_append_json_str(resp, dgroups[i].copies[k]->path);
            db_printf(resp, ",\"size\":%llu,\"mtime\":%lld}", dgroups[i].copies[k]->size, dgroups[i].copies[k]->mtime);
        }
        db_append(resp, "]}");
    }

    db_printf(resp, "]},\"unused\":{\"bytes\":%llu,\"count\":%d,\"items\":[", unused_b, unused_n);
    for (int i = 0; i < unused_n; i++) {
        if (i > 0) db_append_n(resp, ",", 1);
        db_append(resp, "{\"pkg\":");
        db_append_json_str(resp, unused[i].pkg);
        db_printf(resp, ",\"total_bytes\":%llu,\"unused_days\":%d}", unused[i].total_b, unused[i].unused_days);
    }
    db_append(resp, "]}}");

    free(dgroups);
    if (ws) {
        if (ws->dups) {
            for (int i = 0; i < ws->dup_cnt; i++) free(ws->dups[i].path);
            free(ws->dups);
        }
        free(ws);
    }
    free(apps);
    cache_put_copy(&g_cache_clean_scan, resp->data, resp->len, now);
}

static int extract_corpse_sub_pkg(const char *p, const StorageVol *vols, int nvols,
                                  char *clean_out, size_t clean_sz,
                                  int *out_is_media, char *pkg_out, size_t pkg_sz) {
    if (out_is_media) *out_is_media = 0;
    if (pkg_out && pkg_sz > 0) pkg_out[0] = '\0';
    if (sanitize_sdcard_path_mode(p, clean_out, clean_sz, 2, NULL) != 0) return 0;
    struct stat st;
    if (lstat(clean_out, &st) != 0 || !S_ISDIR(st.st_mode)) return 0;
    for (int v = 0; v < nvols; v++) {
        static const char *const subs[] = {"/Android/data/", "/Android/obb/", "/Android/media/", NULL};
        for (int s = 0; subs[s]; s++) {
            char pfx[PATH_MAX];
            snprintf(pfx, sizeof(pfx), "%s%s", vols[v].path, subs[s]);
            size_t plen = strlen(pfx);
            if (strncmp(clean_out, pfx, plen) == 0 && clean_out[plen] && strchr(clean_out + plen, '/') == NULL) {
                const char *pkg = clean_out + plen;
                if (!is_corpse_safe_name(pkg)) return 0;
                if (s == 2) {
                    if (is_protected_corpse_media_pkg(pkg)) return 0;
                    if (out_is_media) *out_is_media = 1;
                }
                if (pkg_out && pkg_sz > 0) snprintf(pkg_out, pkg_sz, "%.*s", (int)(pkg_sz - 1), pkg);
                return 1;
            }
        }
    }
    return 0;
}

static int is_system_clean_allowed(const char *p, const StorageVol *vols, int nvols, char *clean_out, size_t sz) {
    if (!p || !p[0] || strstr(p, "..") != NULL) return 0;
    struct stat st;
    if (strncmp(p, "/data/anr/", 10) == 0 && p[10] && strchr(p + 10, '/') == NULL) {
        if (lstat(p, &st) == 0 && S_ISREG(st.st_mode)) {
            snprintf(clean_out, sz, "%s", p);
            return 1;
        }
        return 0;
    }
    if (strncmp(p, "/data/tombstones/", 17) == 0 && p[17] && strchr(p + 17, '/') == NULL) {
        if (lstat(p, &st) == 0 && S_ISREG(st.st_mode)) {
            snprintf(clean_out, sz, "%s", p);
            return 1;
        }
        return 0;
    }
    if (sanitize_sdcard_path_mode(p, clean_out, sz, 2, NULL) == 0 &&
        !is_any_volume_root(clean_out, vols, nvols) && !is_in_flow_trash(clean_out)) {
        if (lstat(clean_out, &st) != 0 || S_ISLNK(st.st_mode)) return 0;
        const char *bn = strrchr(clean_out, '/');
        bn = bn ? (bn + 1) : clean_out;
        if (S_ISREG(st.st_mode)) {
            if (!is_temp_junk_name(bn)) return 0;
            if (strcasecmp(bn, "Thumbs.db") == 0 || strcasecmp(bn, "desktop.ini") == 0) return 1;
            time_t now_ts = time(NULL);
            return (now_ts > (time_t)st.st_mtime &&
                    (long long)(now_ts - (time_t)st.st_mtime) >= 86400LL) ? 1 : 0;
        }
        if (S_ISDIR(st.st_mode)) {
            if (strcmp(bn, ".thumbnails") == 0) return 1;
            if (!is_std_top_level_dir_path(clean_out, vols, nvols) && is_dir_truly_empty(clean_out)) return 1;
            return 0;
        }
    }
    return 0;
}

static unsigned long long measure_path_bytes_fast(const char *cp) {
    struct stat st;
    if (lstat(cp, &st) != 0 || S_ISLNK(st.st_mode)) return 0ULL;
    if (!S_ISDIR(st.st_mode)) return (unsigned long long)st.st_size;
    unsigned long long b = 0ULL;
    unsigned long nf = 0, nd = 0;
    stat_recursive_info(cp, 0, &b, &nf, &nd);
    return b;
}

static int clear_dir_contents_at(int root_fd, const char *sub,
                                 unsigned long long *freed_b, int *err_cnt) {
    if (root_fd < 0 || !sub || !sub[0]) return 0;
    int dfd = openat(root_fd, sub, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dfd < 0) return 0;
    DIR *d = fdopendir(dfd);
    if (!d) {
        close(dfd);
        return 0;
    }
    int did_any = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        unsigned long long csz = 0ULL;
        int rc = remove_at_recursive(dirfd(d), de->d_name, 0, &csz);
        if (csz > 0ULL) {
            if (freed_b) *freed_b += csz;
            did_any = 1;
        }
        if (rc == 0) {
            did_any = 1;
        } else if (err_cnt) {
            (*err_cnt)++;
        }
    }
    closedir(d);
    return did_any;
}

static int clear_dir_contents_native(const char *dir, unsigned long long *freed_b, int *err_cnt) {
    int dfd = open(dir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (dfd < 0) return 0;
    DIR *d = fdopendir(dfd);
    if (!d) {
        close(dfd);
        return 0;
    }
    int did_any = 0;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        unsigned long long csz = 0ULL;
        int rc = remove_at_recursive(dirfd(d), de->d_name, 0, &csz);
        if (csz > 0ULL) {
            if (freed_b) *freed_b += csz;
            did_any = 1;
        }
        if (rc == 0) {
            did_any = 1;
        } else if (err_cnt) {
            (*err_cnt)++;
        }
    }
    closedir(d);
    return did_any;
}

static int is_cache_skip_pkg(const char *pkg) {
    return (!pkg || !pkg[0] || strcmp(pkg, "android") == 0 || strcmp(pkg, COMPANION_PKG) == 0);
}

static int open_trusted_root_with_fallback(const char *primary, const char *fallback) {
    int fd = open(primary, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0 && (errno == ELOOP || errno == ENOTDIR) && fallback && fallback[0]) {
        fd = open(fallback, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    }
    return fd;
}

static void clear_one_pkg_cache_dirs(const char *pkg, const StorageVol *vols, int nvols,
                                     char *const *run_pkgs, int run_cnt,
                                     unsigned long long *freed_b, int *deleted, int *failed) {
    if (is_cache_skip_pkg(pkg) || !is_valid_pkg_name(pkg)) {
        if (failed) (*failed)++;
        return;
    }
    const char *kp = pkg;
    int is_run = (run_cnt > 0 && run_pkgs &&
                  bsearch(&kp, run_pkgs, (size_t)run_cnt, sizeof(char *), cmp_str_ptr) != NULL);
    char scan_roots[MAX_STOR_VOLS + 2][PATH_MAX];
    int clear_code[MAX_STOR_VOLS + 2];
    int nroots = 0;
    snprintf(scan_roots[nroots], PATH_MAX, "/data/user/0");
    clear_code[nroots++] = !is_run;
    snprintf(scan_roots[nroots], PATH_MAX, "/data/user_de/0");
    clear_code[nroots++] = !is_run;
    for (int v = 0; v < nvols && nroots < MAX_STOR_VOLS + 2; v++) {
        snprintf(scan_roots[nroots], PATH_MAX, "%s/Android/data", vols[v].path);
        clear_code[nroots++] = 0;
    }
    int pkg_err = 0, pkg_hit = 0;
    for (int i = 0; i < nroots; i++) {
        int rfd = open_trusted_root_with_fallback(
            scan_roots[i], strcmp(scan_roots[i], "/data/user/0") == 0 ? "/data/data" : NULL);
        if (rfd < 0) continue;
        int afd = openat(rfd, pkg, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
        close(rfd);
        if (afd < 0) continue;
        if (clear_dir_contents_at(afd, "cache", freed_b, &pkg_err)) pkg_hit = 1;
        if (clear_code[i] && clear_dir_contents_at(afd, "code_cache", freed_b, &pkg_err)) pkg_hit = 1;
        close(afd);
    }
    if (pkg_hit && deleted) (*deleted)++;
    if (pkg_err > 0 && failed) (*failed)++;
}

static void native_clear_app_cache(char (*pkgs)[PATH_MAX], int pkcnt, int clear_all,
                                   unsigned long long *freed_b, int *deleted, int *failed) {
    char **run_pkgs = NULL;
    int run_cnt = 0;
    load_running_pkgs_proc(&run_pkgs, &run_cnt);
    StorageVol vols[MAX_STOR_VOLS];
    int nvols = discover_storage_volumes(vols);

    if (!clear_all && pkgs && pkcnt > 0) {
        for (int i = 0; i < pkcnt; i++) {
            clear_one_pkg_cache_dirs(pkgs[i], vols, nvols, run_pkgs, run_cnt, freed_b, deleted, failed);
        }
        free_pkg_list(run_pkgs, run_cnt);
        return;
    }

    char scan_roots[MAX_STOR_VOLS + 2][PATH_MAX];
    int allow_code[MAX_STOR_VOLS + 2];
    int nroots = 0;
    snprintf(scan_roots[nroots], PATH_MAX, "/data/user/0");
    allow_code[nroots++] = 1;
    snprintf(scan_roots[nroots], PATH_MAX, "/data/user_de/0");
    allow_code[nroots++] = 1;
    for (int v = 0; v < nvols && nroots < MAX_STOR_VOLS + 2; v++) {
        snprintf(scan_roots[nroots], PATH_MAX, "%s/Android/data", vols[v].path);
        allow_code[nroots++] = 0;
    }

    for (int r = 0; r < nroots; r++) {
        int rfd = open_trusted_root_with_fallback(
            scan_roots[r], strcmp(scan_roots[r], "/data/user/0") == 0 ? "/data/data" : NULL);
        if (rfd < 0) continue;
        DIR *rd = fdopendir(rfd);
        if (!rd) {
            close(rfd);
            continue;
        }
        struct dirent *de;
        while ((de = readdir(rd)) != NULL) {
            if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
            if (is_cache_skip_pkg(de->d_name) || !is_valid_pkg_name(de->d_name)) continue;
            int afd = openat(dirfd(rd), de->d_name, O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
            if (afd < 0) continue;

            const char *kp = de->d_name;
            int is_run = (run_cnt > 0 && run_pkgs &&
                          bsearch(&kp, run_pkgs, (size_t)run_cnt, sizeof(char *), cmp_str_ptr) != NULL);
            int perr = 0, phit = 0;
            if (clear_dir_contents_at(afd, "cache", freed_b, &perr)) phit = 1;
            if (allow_code[r] && !is_run && clear_dir_contents_at(afd, "code_cache", freed_b, &perr)) phit = 1;
            close(afd);
            if (phit && deleted) (*deleted)++;
            if (perr > 0 && failed) (*failed)++;
        }
        closedir(rd);
    }
    free_pkg_list(run_pkgs, run_cnt);
}

static void clean_safe_tree_native(const char *dir, int depth, int *budget, time_t now_ts,
                                   unsigned long long *freed_b, int *deleted, int *failed) {
    if (depth > 6 || !budget || *budget <= 0) return;
    DIR *d = opendir(dir);
    if (!d) return;
    struct dirent *de;
    while ((de = readdir(d)) != NULL) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if ((*budget)-- <= 0) break;
        if (strcmp(de->d_name, ".flow_trash") == 0) continue;
        if (depth == 0 && strcmp(de->d_name, "Android") == 0) continue;
        if (de->d_name[0] == '.') continue;
        char full[PATH_MAX];
        if (strlen(dir) + 1 + strlen(de->d_name) >= sizeof(full)) continue;
        snprintf(full, sizeof(full), "%s/%s", dir, de->d_name);
        struct stat st;
        if (lstat(full, &st) != 0 || S_ISLNK(st.st_mode)) continue;
        if (S_ISDIR(st.st_mode)) {
            clean_safe_tree_native(full, depth + 1, budget, now_ts, freed_b, deleted, failed);
            if (depth >= 1 && depth <= 3 && de->d_name[0] != '.' && is_dir_truly_empty(full)) {
                if (rmdir(full) == 0 && deleted) (*deleted)++;
            }
        } else if (S_ISREG(st.st_mode)) {
            if (is_temp_junk_name(de->d_name)) {
                int age_ok = (strcasecmp(de->d_name, "Thumbs.db") == 0 ||
                              strcasecmp(de->d_name, "desktop.ini") == 0) ||
                             (now_ts > (time_t)st.st_mtime &&
                              (long long)(now_ts - (time_t)st.st_mtime) >= 86400LL);
                if (age_ok) {
                    unsigned long long fsz = (unsigned long long)st.st_size;
                    if (unlink(full) == 0) {
                        if (freed_b) *freed_b += fsz;
                        if (deleted) (*deleted)++;
                    } else if (failed) {
                        (*failed)++;
                    }
                }
            }
        }
    }
    closedir(d);
}

static void record_clean_last(unsigned long long freed_b) {
    char tmp_cl[192];
    snprintf(tmp_cl, sizeof(tmp_cl), "%s.tmp", CLEAN_LAST_PATH);
    FILE *lcf = fopen(tmp_cl, "w");
    if (lcf) {
        fprintf(lcf, "%lld|%llu\n", (long long)time(NULL), freed_b / 1024ULL);
        fclose(lcf);
        chmod(tmp_cl, 0644);
        rename(tmp_cl, CLEAN_LAST_PATH);
    }
}

static void native_clean_all_safe(unsigned long long *freed_b, int *deleted, int *failed) {
    *freed_b = 0ULL;
    if (deleted) *deleted = 0;
    if (failed) *failed = 0;

    native_clear_app_cache(NULL, 0, 1, freed_b, deleted, failed);

    const char *crash_dirs[2] = {"/data/anr", "/data/tombstones"};
    for (int i = 0; i < 2; i++) {
        struct stat st;
        if (lstat(crash_dirs[i], &st) == 0 && S_ISDIR(st.st_mode)) {
            int perr = 0;
            if (clear_dir_contents_native(crash_dirs[i], freed_b, &perr) && deleted) (*deleted)++;
            if (perr > 0 && failed) (*failed)++;
        }
    }

    time_t now_ts = time(NULL);
    StorageVol vols[MAX_STOR_VOLS];
    int nvols = discover_storage_volumes(vols);
    for (int v = 0; v < nvols; v++) {
        static const char *const th_subs[3] = {"DCIM/.thumbnails", "Pictures/.thumbnails", "Movies/.thumbnails"};
        for (int s = 0; s < 3; s++) {
            char thd[PATH_MAX];
            snprintf(thd, sizeof(thd), "%s/%s", vols[v].path, th_subs[s]);
            struct stat st;
            if (lstat(thd, &st) == 0 && S_ISDIR(st.st_mode)) {
                int perr = 0;
                if (clear_dir_contents_native(thd, freed_b, &perr) && deleted) (*deleted)++;
                if (perr > 0 && failed) (*failed)++;
            }
        }
        int cbudget = (v == 0) ? 5000 : 3500;
        clean_safe_tree_native(vols[v].path, 0, &cbudget, now_ts, freed_b, deleted, failed);
    }

    char open_dir[PATH_MAX];
    snprintf(open_dir, sizeof(open_dir), "%s/cache/open", COMPANION_DATA_DIR);
    DIR *od = opendir(open_dir);
    if (od) {
        struct dirent *de;
        while ((de = readdir(od)) != NULL) {
            if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
            char cp[PATH_MAX];
            if (strlen(open_dir) + 1 + strlen(de->d_name) >= sizeof(cp)) continue;
            snprintf(cp, sizeof(cp), "%s/%s", open_dir, de->d_name);
            struct stat st;
            if (lstat(cp, &st) != 0 || S_ISLNK(st.st_mode)) continue;
            if (now_ts > (time_t)st.st_mtime && (long long)(now_ts - (time_t)st.st_mtime) >= 600LL) {
                unsigned long long csz = measure_path_bytes_fast(cp);
                if (remove_recursive(cp, 0) == 0) {
                    *freed_b += csz;
                    if (deleted) (*deleted)++;
                } else if (failed) {
                    (*failed)++;
                }
            }
        }
        closedir(od);
    }
    record_clean_last(*freed_b);
}

static int write_f2fs_gc_urgent(const HwCaps *hc, int val) {
    if (!hc || !hc->f2fs_available || !hc->f2fs_sysfs_dir[0]) return -1;
    char gc_path[160];
    snprintf(gc_path, sizeof(gc_path), "%s/gc_urgent", hc->f2fs_sysfs_dir);
    const char *sval = val ? "1\n" : "0\n";
    for (int attempt = 0; attempt < 3; attempt++) {
        int fd = open(gc_path, O_WRONLY | O_CLOEXEC);
        if (fd < 0) {
            if (errno == EAGAIN) {
                usleep(50000);
                continue;
            }
            return -1;
        }
        ssize_t w = write(fd, sval, 2);
        int saved_err = errno;
        close(fd);
        if (w == 2) return 0;
        if (saved_err == EAGAIN) {
            usleep(50000);
            continue;
        }
        return -1;
    }
    return -1;
}

static void record_f2fs_gc_last(long start_seg, long end_seg, const char *status) {
    FILE *f = fopen(F2FS_GC_LAST_PATH, "w");
    if (!f) return;
    fprintf(f, "%lld|%ld|%ld|%s\n", (long long)time(NULL), start_seg, end_seg, status ? status : "ok");
    fclose(f);
    chmod(F2FS_GC_LAST_PATH, 0644);
}

static void *f2fs_idle_gc_thread_fn(void *arg) {
    (void)arg;
    set_thread_bg_prio();
    pthread_mutex_lock(&g_f2fs_gc_mu);
    if (g_f2fs_gc_busy || !g_hw_ptr || !g_hw_ptr->f2fs_available || !g_hw_ptr->f2fs_sysfs_dir[0]) {
        pthread_mutex_unlock(&g_f2fs_gc_mu);
        return NULL;
    }
    g_f2fs_gc_busy = 1;
    HwCaps lhc = *g_hw_ptr;
    pthread_mutex_unlock(&g_f2fs_gc_mu);

    char dirty_path[160];
    snprintf(dirty_path, sizeof(dirty_path), "%s/dirty_segments", lhc.f2fs_sysfs_dir);
    long dirty_start = read_file_long(dirty_path, -1);
    long dirty_end = dirty_start;
    const char *res_status = "clean";

    if (dirty_start > 20) {
        if (write_f2fs_gc_urgent(&lhc, 1) == 0) {
            long best_dirty = dirty_start;
            int stall = 0;
            res_status = "done";
            for (int i = 0; i < 60 && !g_stop; i++) {
                sleep(2);
                if (g_stop || is_screen_on(&lhc)) {
                    res_status = "abort_screen";
                    break;
                }
                BatteryInfo lb;
                memset(&lb, 0, sizeof(lb));
                read_battery(&lb, &lhc, 0);
                if (!lb.usb_online || lb.capacity < 45 || lb.temp_c >= 42.0) {
                    res_status = "abort_guard";
                    break;
                }
                long cur_d = read_file_long(dirty_path, -1);
                if (cur_d >= 0) {
                    dirty_end = cur_d;
                    if (cur_d <= 20) {
                        res_status = "clean";
                        break;
                    }
                    if (cur_d < best_dirty) {
                        best_dirty = cur_d;
                        stall = 0;
                    } else {
                        stall++;
                        if (stall >= 15) {
                            res_status = "stalled";
                            break;
                        }
                    }
                }
            }
            write_f2fs_gc_urgent(&lhc, 0);
        } else {
            res_status = "err_write";
        }
        long after_d = read_file_long(dirty_path, -1);
        if (after_d >= 0) dirty_end = after_d;
    }

    record_f2fs_gc_last(dirty_start, dirty_end, res_status);
    pthread_mutex_lock(&g_f2fs_gc_mu);
    g_f2fs_gc_busy = 0;
    pthread_mutex_unlock(&g_f2fs_gc_mu);
    return NULL;
}

static void recover_stale_runtime_guards(const HwCaps *hc) {
    if (access(THERMAL_PAUSED_PATH, F_OK) == 0) {
        char svc[64] = {0};
        read_file_str(THERMAL_PAUSED_PATH, svc, sizeof(svc));
        if (!svc[0] && hc && hc->thermal_svc[0]) {
            snprintf(svc, sizeof(svc), "%s", hc->thermal_svc);
        }
        if (svc[0]) {
            char *argv[] = {"start", svc, NULL};
            run_exec_capture_timeout("/system/bin/start", argv, NULL, 8);
        }
        unlink(THERMAL_PAUSED_PATH);
    }
    if (access(GAME_NET_SNAP_PATH, F_OK) == 0) {
        run_quiet_cmd_tmo(CTL_BIN_PATH " game_net_exit", 15);
    }
    if (hc && hc->f2fs_available && hc->f2fs_sysfs_dir[0]) {
        char gc_path[160];
        snprintf(gc_path, sizeof(gc_path), "%s/gc_urgent", hc->f2fs_sysfs_dir);
        if (read_file_long(gc_path, 0) != 0) {
            write_f2fs_gc_urgent(hc, 0);
        }
    }
}

typedef struct {
    int target_fd;
    int redir_fd;
    ino_t redir_ino;
    dev_t redir_dev;
} AdblockSusfsPin;

static void close_adblock_susfs_pin(AdblockSusfsPin *pin) {
    if (!pin) return;
    if (pin->target_fd >= 0) { close(pin->target_fd); pin->target_fd = -1; }
    if (pin->redir_fd >= 0) { close(pin->redir_fd); pin->redir_fd = -1; }
    pin->redir_ino = 0;
    pin->redir_dev = 0;
}

static int refresh_susfs_hosts_redirect(const char *target_path, const char *redir_path) {
    static const char *const ksu_susfs_bins[] = {
        "/data/adb/ksu/bin/ksu_susfs",
        "/data/adb/ap/bin/ksu_susfs",
        "/system/bin/ksu_susfs",
        NULL
    };
    for (int i = 0; ksu_susfs_bins[i]; i++) {
        if (access(ksu_susfs_bins[i], X_OK) == 0) {
            char *argv[] = {(char *)ksu_susfs_bins[i], "add_open_redirect",
                            (char *)target_path, (char *)redir_path, "1", NULL};
            if (run_exec_capture_timeout(ksu_susfs_bins[i], argv, NULL, 8) == 0) return 0;
        }
    }
    static const char *const ksud_bins[] = {
        "/data/adb/ksud",
        "/data/adb/ksu/bin/ksud",
        NULL
    };
    for (int i = 0; ksud_bins[i]; i++) {
        if (access(ksud_bins[i], X_OK) == 0) {
            char *argv[] = {(char *)ksud_bins[i], "susfs", "add_open_redirect",
                            (char *)target_path, (char *)redir_path, "1", NULL};
            if (run_exec_capture_timeout(ksud_bins[i], argv, NULL, 8) == 0) return 0;
        }
    }
    return -1;
}

static int sync_adblock_susfs_pin(const FlowConfig *cfg, AdblockSusfsPin *pin,
                                  const char *mark_path, const char *target_path,
                                  const char *redir_path,
                                  int (*refresh_cb)(const char *, const char *)) {
    if (!cfg || !pin) return 0;
    int want_pin = (cfg->adblock_enabled && strcmp(cfg->adblock_mode, "hosts") == 0);
    if (!want_pin) {
        if (pin->target_fd >= 0 || pin->redir_fd >= 0) close_adblock_susfs_pin(pin);
        return 0;
    }
    struct stat mst;
    if (stat(mark_path, &mst) != 0) {
        if (pin->target_fd >= 0 || pin->redir_fd >= 0) close_adblock_susfs_pin(pin);
        return 0;
    }

    struct stat rst;
    if (stat(redir_path, &rst) != 0 || !S_ISREG(rst.st_mode)) {
        close_adblock_susfs_pin(pin);
        return 0;
    }

    if (pin->target_fd >= 0 && pin->redir_fd >= 0 &&
        pin->redir_ino == rst.st_ino && pin->redir_dev == rst.st_dev) {
        return 1;
    }

    close_adblock_susfs_pin(pin);
    int tfd = open(target_path, O_RDONLY | O_CLOEXEC);
    int rfd = open(redir_path, O_RDONLY | O_CLOEXEC);
    if (tfd < 0 || rfd < 0) {
        if (tfd >= 0) close(tfd);
        if (rfd >= 0) close(rfd);
        return 0;
    }
    struct stat fst_r;
    if (fstat(rfd, &fst_r) != 0) {
        close(tfd);
        close(rfd);
        return 0;
    }
    pin->target_fd = tfd;
    pin->redir_fd = rfd;
    pin->redir_ino = fst_r.st_ino;
    pin->redir_dev = fst_r.st_dev;
    if (refresh_cb) {
        (void)refresh_cb(target_path, redir_path);
    }
    return 1;
}

static void *sched_clean_thread_fn(void *arg) {
    (void)arg;
    set_thread_bg_prio();
    pthread_mutex_lock(&g_clean_mu);
    if (g_clean_busy) {
        pthread_mutex_unlock(&g_clean_mu);
        return NULL;
    }
    g_clean_busy = 1;
    pthread_mutex_unlock(&g_clean_mu);

    unsigned long long freed_b = 0ULL;
    int deleted = 0, failed = 0;
    native_clean_all_safe(&freed_b, &deleted, &failed);
    (void)deleted;
    (void)failed;

    pthread_mutex_lock(&g_clean_mu);
    g_clean_busy = 0;
    pthread_mutex_unlock(&g_clean_mu);
    ipc_invalidate_caches("storage");
    return NULL;
}

static void handle_api_clean_run(const char *body, DynBuf *resp, int *http_code) {
    char action[32] = {0};
    if (json_get_str(body, "action", action, sizeof(action)) != 0) {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"missing_action\"}");
        return;
    }

    if (strcmp(action, "cache") != 0 && strcmp(action, "corpses") != 0 &&
        strcmp(action, "system") != 0 && strcmp(action, "duplicates") != 0 &&
        strcmp(action, "all_safe") != 0) {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"unknown_action\"}");
        return;
    }

    StorageVol vols[MAX_STOR_VOLS];
    int nvols = discover_storage_volumes(vols);
    char (*paths)[PATH_MAX] = calloc(1024, sizeof(char[PATH_MAX]));
    if (!paths) {
        *http_code = 500;
        db_append(resp, "{\"ok\":false,\"err\":\"oom\"}");
        return;
    }
    int pcnt = json_get_str_array(body, "paths", paths, 1024);

    if ((strcmp(action, "corpses") == 0 || strcmp(action, "system") == 0 ||
         strcmp(action, "duplicates") == 0) && pcnt <= 0) {
        free(paths);
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"missing_paths\"}");
        return;
    }

    int busy_locked = 0;
    if (!g_test_ipc_mode) {
        pthread_mutex_lock(&g_clean_mu);
        if (g_clean_busy) {
            pthread_mutex_unlock(&g_clean_mu);
            free(paths);
            *http_code = 409;
            db_append(resp, "{\"ok\":false,\"err\":\"clean_in_progress\"}");
            return;
        }
        g_clean_busy = 1;
        busy_locked = 1;
        pthread_mutex_unlock(&g_clean_mu);
    }

    unsigned long long freed_b = 0ULL;
    int deleted = 0, failed = 0;

    if (strcmp(action, "cache") == 0) {
        if (!g_test_ipc_mode) {
            int has_pkgs_key = (find_json_key_val(body, "pkgs") != NULL);
            char (*pkgs)[PATH_MAX] = calloc(256, sizeof(char[PATH_MAX]));
            int pkcnt = pkgs ? json_get_str_array(body, "pkgs", pkgs, 256) : 0;
            if (has_pkgs_key && pkcnt == 0) {
                /* Explicit empty selection must never wipe all app caches. */
            } else if (pkcnt > 0) {
                native_clear_app_cache(pkgs, pkcnt, 0, &freed_b, &deleted, &failed);
            } else {
                native_clear_app_cache(NULL, 0, 1, &freed_b, &deleted, &failed);
            }
            free(pkgs);
        }
    } else if (strcmp(action, "corpses") == 0 || strcmp(action, "system") == 0 ||
               strcmp(action, "duplicates") == 0) {
        char **inst_pkgs = NULL;
        int inst_n = 0;
        int is_corpses = (strcmp(action, "corpses") == 0);
        if (is_corpses && load_all_installed_pkgs(&inst_pkgs, &inst_n) != 0) {
            if (busy_locked) {
                pthread_mutex_lock(&g_clean_mu);
                g_clean_busy = 0;
                pthread_mutex_unlock(&g_clean_mu);
            }
            free(paths);
            *http_code = 500;
            db_append(resp, "{\"ok\":false,\"err\":\"pkg_list_unavailable\"}");
            return;
        }
        for (int i = 0; i < pcnt; i++) {
            char cp[PATH_MAX] = {0};
            int valid = 0;
            if (is_corpses) {
                int is_med = 0;
                char pkg[MAX_PKG_LEN] = {0};
                if (extract_corpse_sub_pkg(paths[i], vols, nvols, cp, sizeof(cp), &is_med, pkg, sizeof(pkg))) {
                    const char *kp = pkg;
                    (void)is_med;
                    if (bsearch(&kp, inst_pkgs, (size_t)inst_n, sizeof(char *), cmp_str_ptr) == NULL) {
                        valid = 1;
                    }
                }
            } else if (strcmp(action, "system") == 0) {
                valid = is_system_clean_allowed(paths[i], vols, nvols, cp, sizeof(cp));
            } else {
                struct stat st;
                valid = (sanitize_sdcard_path_mode(paths[i], cp, sizeof(cp), 2, NULL) == 0 &&
                         lstat(cp, &st) == 0 && S_ISREG(st.st_mode));
            }
            if (!valid) { failed++; continue; }
            unsigned long long item_b = measure_path_bytes_fast(cp);
            if (g_test_ipc_mode || remove_recursive(cp, 0) == 0) {
                freed_b += item_b;
                deleted++;
            } else {
                failed++;
            }
        }
        free_pkg_list(inst_pkgs, inst_n);
    } else if (strcmp(action, "all_safe") == 0) {
        if (!g_test_ipc_mode) {
            native_clean_all_safe(&freed_b, &deleted, &failed);
        }
    }

    if (busy_locked) {
        pthread_mutex_lock(&g_clean_mu);
        g_clean_busy = 0;
        pthread_mutex_unlock(&g_clean_mu);
    }

    free(paths);
    if (g_test_ipc_mode) {
        db_printf(resp,
                  "{\"ok\":true,\"action\":\"%s\",\"freed_bytes\":0,\"deleted\":%d,\"failed\":0,\"dry_run\":true}",
                  action, deleted);
        return;
    }
    if (deleted > 0 && strcmp(action, "all_safe") != 0) {
        record_clean_last(freed_b);
    }
    ipc_invalidate_caches("storage");
    db_printf(resp,
              "{\"ok\":%s,\"action\":\"%s\",\"freed_bytes\":%llu,\"deleted\":%d,\"failed\":%d%s}",
              (failed == 0) ? "true" : "false", action, freed_b, deleted, failed,
              (deleted > 0 && failed > 0) ? ",\"partial\":true" : "");
}

static void handle_api_appctrl_detail(const char *query, DynBuf *resp, int *http_code) {
    char pkg[160] = {0};
    query_get_param(query, "pkg", pkg, sizeof(pkg));
    if (!pkg[0] || !is_valid_pkg_name(pkg)) {
        *http_code = 400;
        db_append(resp, "{\"ok\":false,\"err\":\"invalid_pkg\"}");
        return;
    }
    if (g_test_ipc_mode) {
        db_append(resp, "{\"ok\":true,\"pkg\":");
        db_append_json_str(resp, pkg);
        db_append(resp, ",\"autostart_blocked\":false,\"run_bg\":true,\"clipboard\":true,\"location\":true,\"wakelock\":true,\"disabled\":false,\"dry_run\":true}");
        return;
    }
    pthread_mutex_lock(&g_ctl_mu);
    char *argv[] = {"sh", CTL_BIN_PATH, "appctrl_detail", pkg, NULL};
    int rc = run_exec_capture("/system/bin/sh", argv, resp);
    pthread_mutex_unlock(&g_ctl_mu);
    if (resp->len == 0) {
        db_printf(resp, "{\"ok\":false,\"err\":\"ctl_empty\",\"rc\":%d}", rc);
    }
}

static void handle_ipc_client(int cfd) {
    struct timeval tv = {5, 0};
    setsockopt(cfd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(cfd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    size_t cap = 8192, len = 0;
    char *req = malloc(cap);
    if (!req) return;

    int has_hdr = 0;
    size_t content_len = 0;
    size_t hdr_bytes = 0;
    while (len + 1 < 270000) {
        if (len + 2048 >= cap) {
            size_t ncap = cap * 2;
            char *nr = realloc(req, ncap);
            if (!nr) { free(req); return; }
            req = nr;
            cap = ncap;
        }
        ssize_t r = recv(cfd, req + len, cap - len - 1, 0);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        len += (size_t)r;
        req[len] = '\0';

        if (!has_hdr) {
            char *he = strstr(req, "\r\n\r\n");
            if (he) {
                has_hdr = 1;
                hdr_bytes = (size_t)(he - req) + 4;
                char *cl = strcasestr(req, "\nContent-Length:");
                if (cl && cl < he) {
                    long v = atol(cl + 16);
                    if (v < 0 || v > 262144 || hdr_bytes + (size_t)v > 270000) {
                        const char err[] = "{\"ok\":false,\"err\":\"payload_too_large\"}";
                        send_http_json(cfd, 413, err, sizeof(err) - 1);
                        free(req);
                        return;
                    }
                    content_len = (size_t)v;
                }
            }
        }
        if (has_hdr && len >= hdr_bytes + content_len) break;
    }

    if (!has_hdr || len < hdr_bytes + content_len) {
        const char err[] = "{\"ok\":false,\"err\":\"incomplete_body\"}";
        if (has_hdr) send_http_json(cfd, 400, err, sizeof(err) - 1);
        free(req);
        return;
    }
    /* Compute pointers after final realloc so hdr_end and body are never stale. */
    char *hdr_end = req + hdr_bytes - 4;

    /* Parse request line: METHOD /path?query HTTP/1.x */
    char method[16] = {0}, full_target[4096] = {0};
    if (sscanf(req, "%15s %4095s", method, full_target) != 2) {
        const char err[] = "{\"ok\":false,\"err\":\"bad_request\"}";
        send_http_json(cfd, 400, err, sizeof(err) - 1);
        free(req);
        return;
    }

    /* Verify mandatory X-Flow-Token header in constant time */
    char token[80] = {0};
    for (char *lp = strstr(req, "\r\n"); lp && lp < hdr_end;) {
        lp += 2;
        char *le = strstr(lp, "\r\n");
        if (!le || le == lp) break;
        if (strncasecmp(lp, "X-Flow-Token:", 13) == 0) {
            const char *vp = lp + 13;
            while (vp < le && (*vp == ' ' || *vp == '\t')) vp++;
            size_t vl = (size_t)(le - vp);
            while (vl > 0 && (vp[vl - 1] == ' ' || vp[vl - 1] == '\t')) vl--;
            if (vl < sizeof(token)) {
                memcpy(token, vp, vl);
                token[vl] = '\0';
            }
            break;
        }
        lp = le;
    }

    if (!const_time_eq(token, g_ipc_token, 64)) {
        const char unauth[] = "{\"ok\":false,\"err\":\"unauthorized\"}";
        send_http_json(cfd, 401, unauth, sizeof(unauth) - 1);
        free(req);
        return;
    }

    char *qmark = strchr(full_target, '?');
    const char *query = qmark ? (qmark + 1) : "";
    if (qmark) *qmark = '\0';
    const char *path = full_target;

    const char *body = req + hdr_bytes;
    if (len > hdr_bytes + content_len) {
        req[hdr_bytes + content_len] = '\0';
    }

    char force_s[16] = {0};
    query_get_param(query, "force", force_s, sizeof(force_s));
    int force = (strcmp(force_s, "1") == 0 || strcmp(force_s, "true") == 0);

    if (strcmp(method, "GET") == 0 && strcmp(path, "/api/app/icon") == 0) {
        handle_api_app_icon(cfd, query);
        free(req);
        return;
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/files/raw") == 0) {
        handle_api_files_raw(cfd, query);
        free(req);
        return;
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/files/thumb") == 0) {
        handle_api_files_thumb(cfd, query);
        free(req);
        return;
    }

    DynBuf resp;
    db_init(&resp, 2048);
    int http_code = 200;

    if (strcmp(method, "GET") == 0 && strcmp(path, "/api/ping") == 0) {
        db_printf(&resp, "{\"ok\":true,\"version\":\"%s\",\"pid\":%d,\"port\":%d}",
                  FLOW_ENGINE_VERSION, (int)getpid(), g_ipc_port);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/app/meta") == 0) {
        handle_api_app_meta(force, &resp);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/live") == 0) {
        g_last_api_ts = time(NULL);
        pthread_mutex_lock(&g_ipc_mu);
        if (g_live_ram_json && g_live_ram_len > 0) {
            db_append_n(&resp, g_live_ram_json, g_live_ram_len);
        }
        pthread_mutex_unlock(&g_ipc_mu);
        if (resp.len == 0) {
            char *fb = NULL;
            size_t fcap = 0;
            FILE *ff = fopen(LIVE_JSON_PATH, "r");
            if (ff) {
                fseek(ff, 0, SEEK_END);
                long sz = ftell(ff);
                fseek(ff, 0, SEEK_SET);
                if (sz > 0 && sz < 262144) {
                    fb = malloc((size_t)sz + 1);
                    if (fb) {
                        fcap = fread(fb, 1, (size_t)sz, ff);
                        db_append_n(&resp, fb, fcap);
                        free(fb);
                    }
                }
                fclose(ff);
            }
        }
        if (resp.len == 0) db_append(&resp, "{}");
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/state") == 0) {
        g_last_api_ts = time(NULL);
        pthread_mutex_lock(&g_ipc_mu);
        if (g_state_ram_json && g_state_ram_len > 0) {
            db_append_n(&resp, g_state_ram_json, g_state_ram_len);
        }
        pthread_mutex_unlock(&g_ipc_mu);
        if (resp.len == 0) {
            FILE *ff = fopen(STATE_JSON_PATH, "r");
            if (ff) {
                char chunk[4096];
                size_t rn;
                while ((rn = fread(chunk, 1, sizeof(chunk), ff)) > 0) {
                    db_append_n(&resp, chunk, rn);
                }
                fclose(ff);
            }
        }
        if (resp.len == 0) db_append(&resp, "{\"ok\":false,\"err\":\"state_not_ready\"}");
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/telemetry") == 0) {
        g_last_api_ts = time(NULL);
        FILE *ff = fopen(TELEMETRY_JSON_PATH, "r");
        if (ff) {
            char chunk[4096];
            size_t rn;
            while ((rn = fread(chunk, 1, sizeof(chunk), ff)) > 0) {
                db_append_n(&resp, chunk, rn);
            }
            fclose(ff);
        }
        if (resp.len == 0) db_append(&resp, "{}");
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/memory") == 0) {
        handle_api_memory(&resp);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/memory/action") == 0) {
        handle_api_memory_action(body, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/storage/breakdown") == 0) {
        handle_api_storage_breakdown(force, &resp);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/storage/apps") == 0) {
        handle_api_storage_apps(force, &resp);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/clean/scan") == 0) {
        handle_api_clean_scan(force, &resp);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/clean/run") == 0) {
        handle_api_clean_run(body, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/files/list") == 0) {
        handle_api_files_list(query, &resp, &http_code);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/files/op") == 0) {
        handle_api_files_op(body, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/firewall/state") == 0) {
        run_cached_ctl_get(&g_cache_firewall, "firewall_state", force, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/adblock/state") == 0) {
        run_cached_ctl_get(&g_cache_adblock, "adblock_state", force, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/appctrl/state") == 0) {
        run_cached_ctl_get(&g_cache_appctrl, "appctrl_state", force, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/appctrl/detail") == 0) {
        handle_api_appctrl_detail(query, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/hib/state") == 0) {
        handle_api_hib_state(force, &resp);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/hib/now") == 0) {
        handle_api_hib_now(body, &resp);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/apps") == 0) {
        run_cached_ctl_get(&g_cache_apps, "list_apps", force, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/game/state") == 0) {
        run_cached_ctl_get(&g_cache_game_state, "game_state", force, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/doze/whitelist") == 0) {
        run_cached_ctl_get(&g_cache_doze_wl, "doze_whitelist", force, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/battery_details") == 0) {
        run_cached_ctl_get(&g_cache_batt_details, "battery_details", force, &resp, &http_code);
    } else if (strcmp(method, "GET") == 0 && strcmp(path, "/api/qs/state") == 0) {
        handle_api_qs_state(&resp);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/qs/toggle") == 0) {
        handle_api_qs_toggle(body, &resp, &http_code);
    } else if (strcmp(method, "POST") == 0 && strcmp(path, "/api/ctl") == 0) {
        handle_api_ctl(body, &resp, &http_code);
    } else {
        http_code = 404;
        db_append(&resp, "{\"ok\":false,\"err\":\"not_found\"}");
    }

    send_http_json(cfd, http_code, resp.data ? resp.data : "{}", resp.len);
    db_free(&resp);
    free(req);
}

static int ipc_init_server(void) {
    gen_random_hex_token(g_ipc_token);
    int lfd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (lfd < 0) return -1;
    int one = 1;
    setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

    struct sockaddr_in sa;
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    sa.sin_port = 0; /* OS-assigned random ephemeral port per boot */

    if (bind(lfd, (struct sockaddr *)&sa, sizeof(sa)) != 0) {
        close(lfd);
        return -1;
    }
    socklen_t slen = sizeof(sa);
    if (getsockname(lfd, (struct sockaddr *)&sa, &slen) != 0) {
        close(lfd);
        return -1;
    }
    if (listen(lfd, 16) != 0) {
        close(lfd);
        return -1;
    }
    g_ipc_port = (int)ntohs(sa.sin_port);
    g_ipc_listen_fd = lfd;
    return 0;
}

static void *ipc_client_worker_fn(void *arg) {
    int cfd = (int)(intptr_t)arg;
    handle_ipc_client(cfd);
    close(cfd);
    pthread_mutex_lock(&g_ipc_mu);
    if (g_ipc_workers > 0) g_ipc_workers--;
    pthread_mutex_unlock(&g_ipc_mu);
    return NULL;
}

static void ipc_server_loop(void) {
    struct pollfd pfds[2];
    pthread_attr_t attr;
    int has_attr = (pthread_attr_init(&attr) == 0);
    if (has_attr) pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

    while (!g_stop && g_ipc_listen_fd >= 0) {
        pfds[0].fd = g_ipc_listen_fd;
        pfds[0].events = POLLIN;
        pfds[0].revents = 0;
        nfds_t nfds = 1;
        int timeout_ms = 500;
        if (g_ipc_stop_pipe[0] >= 0) {
            pfds[1].fd = g_ipc_stop_pipe[0];
            pfds[1].events = POLLIN;
            pfds[1].revents = 0;
            nfds = 2;
            timeout_ms = -1;
        }
        int rc = poll(pfds, nfds, timeout_ms);
        if (rc < 0) {
            if (errno == EINTR) continue;
            break;
        }
        if (nfds == 2 && (pfds[1].revents & (POLLIN | POLLERR | POLLHUP))) {
            char drain[32];
            while (read(g_ipc_stop_pipe[0], drain, sizeof(drain)) > 0) {
            }
            break;
        }
        if (pfds[0].revents & (POLLERR | POLLNVAL)) break;
        if (rc == 0 || !(pfds[0].revents & POLLIN)) continue;
        int cfd = accept4(g_ipc_listen_fd, NULL, NULL, SOCK_CLOEXEC);
        if (cfd < 0) continue;

        pthread_mutex_lock(&g_ipc_mu);
        if (g_ipc_workers >= MAX_IPC_WORKERS) {
            pthread_mutex_unlock(&g_ipc_mu);
            const char busy[] = "{\"ok\":false,\"err\":\"server_busy\"}";
            send_http_json(cfd, 503, busy, sizeof(busy) - 1);
            close(cfd);
            continue;
        }
        g_ipc_workers++;
        pthread_mutex_unlock(&g_ipc_mu);

        pthread_t wtid;
        if (pthread_create(&wtid, has_attr ? &attr : NULL,
                           ipc_client_worker_fn, (void *)(intptr_t)cfd) == 0) {
            if (!has_attr) pthread_detach(wtid);
        } else {
            pthread_mutex_lock(&g_ipc_mu);
            if (g_ipc_workers > 0) g_ipc_workers--;
            pthread_mutex_unlock(&g_ipc_mu);
            close(cfd);
        }
    }
    if (has_attr) pthread_attr_destroy(&attr);
}

static void *ipc_server_thread_fn(void *arg) {
    (void)arg;
    ipc_server_loop();
    return NULL;
}

int main(int argc, char **argv) {
    int mode_once = 0;
    int mode_daemon = 0;
    int mode_selftest = 0;
    int mode_init_caps = 0;
    int mode_test_ipc = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--version") == 0) {
            printf("flow_engined %s\n", FLOW_ENGINE_VERSION);
            return 0;
        } else if (strcmp(argv[i], "--once") == 0) {
            mode_once = 1;
        } else if (strcmp(argv[i], "--daemon") == 0) {
            mode_daemon = 1;
        } else if (strcmp(argv[i], "--selftest-hw") == 0) {
            mode_selftest = 1;
        } else if (strcmp(argv[i], "--init-caps") == 0) {
            mode_init_caps = 1;
        } else if (strcmp(argv[i], "--test-ipc") == 0) {
            mode_test_ipc = 1;
        }
    }

    if (mode_init_caps) {
        HwCaps ihw;
        init_hw_caps(&ihw);
        snapshot_stock_charge_cur(&ihw);
        write_hw_caps_env(&ihw);
        snapshot_stock_tuning(&ihw);
        return 0;
    }

    if (mode_selftest) {
        HwCaps shw;
        init_hw_caps(&shw);
        BatteryInfo sbatt;
        read_battery(&sbatt, &shw, 0);
        int scr = is_screen_on(&shw);
        double ct = read_cpu_temp(shw.cpu_zone);
        double st = read_cpu_temp(shw.skin_zone);
        char edev[128], ekver[256], ehla[256], eime[256], ecsw[128], elbl[96], eblbl[96], eglbl[96];
        char eback[256], edrm[256], eio[256], eusb[64], est[64];
        json_escape(shw.device, edev, sizeof(edev));
        json_escape(shw.kernel_version, ekver, sizeof(ekver));
        json_escape(shw.home_launcher, ehla, sizeof(ehla));
        json_escape(shw.ime_pkg, eime, sizeof(eime));
        json_escape(shw.chg_sw_label, ecsw, sizeof(ecsw));
        json_escape(shw.little_label, elbl, sizeof(elbl));
        json_escape(shw.big_label, eblbl, sizeof(eblbl));
        json_escape(shw.gpu_label, eglbl, sizeof(eglbl));
        json_escape(shw.backlight_path, eback, sizeof(eback));
        json_escape(shw.drm_dpms_path, edrm, sizeof(edrm));
        json_escape(shw.io_sched_path, eio, sizeof(eio));
        json_escape(sbatt.usb_type, eusb, sizeof(eusb));
        json_escape(sbatt.status, est, sizeof(est));
        long v_mv = (sbatt.voltage_uv > 0 && sbatt.voltage_uv < 20000)
                        ? sbatt.voltage_uv : (sbatt.voltage_uv / 1000);
        printf(
            "{\n"
            "  \"ok\": true,\n"
            "  \"version\": \"%s\",\n"
            "  \"device\": \"%s\",\n"
            "  \"is_miatoll\": %s,\n"
            "  \"is_flow_kernel\": %s,\n"
            "  \"kernel_version\": \"%s\",\n"
            "  \"sdk_int\": %d,\n"
            "  \"mem_total_mb\": %ld,\n"
            "  \"home_launcher\": \"%s\",\n"
            "  \"ime_pkg\": \"%s\",\n"
            "  \"cpu_clusters\": %d,\n"
            "  \"little_label\": \"%s\",\n"
            "  \"big_label\": \"%s\",\n"
            "  \"gpu_available\": %s,\n"
            "  \"gpu_backend\": \"%s\",\n"
            "  \"gpu_label\": \"%s\",\n"
            "  \"gpu_freq_div\": %ld,\n"
            "  \"io_sched_path\": \"%s\",\n"
            "  \"backlight_path\": \"%s\",\n"
            "  \"drm_dpms_path\": \"%s\",\n"
            "  \"cpu_zone\": %d,\n"
            "  \"skin_zone\": %d,\n"
            "  \"bypass_supported\": %s,\n"
            "  \"bypass_method\": \"%s\",\n"
            "  \"cur_limit_supported\": %s,\n"
            "  \"cur_limit_mode\": \"%s\",\n"
            "  \"stock_charge_max_ma\": %ld,\n"
            "  \"current_invert\": %d,\n"
            "  \"current_div\": %ld,\n"
            "  \"kcal_available\": %s,\n"
            "  \"rro_available\": %s,\n"
            "  \"game_mode_supported\": %s,\n"
            "  \"game_downscale_supported\": %s,\n"
            "  \"soft_hib_native\": %s,\n"
            "  \"probe\": {\n"
            "    \"screen_on\": %s,\n"
            "    \"capacity\": %d,\n"
            "    \"status\": \"%s\",\n"
            "    \"charging_enabled\": %d,\n"
            "    \"usb_online\": %s,\n"
            "    \"usb_type\": \"%s\",\n"
            "    \"signed_ma\": %ld,\n"
            "    \"voltage_mv\": %ld,\n"
            "    \"batt_temp_c\": %.1f,\n"
            "    \"cpu_temp_c\": %.1f,\n"
            "    \"skin_temp_c\": %.1f\n"
            "  }\n"
            "}\n",
            FLOW_ENGINE_VERSION, edev,
            shw.is_miatoll ? "true" : "false",
            shw.is_flow_kernel ? "true" : "false",
            ekver, shw.sdk_int, shw.mem_total_mb, ehla, eime,
            shw.cluster_count, elbl, eblbl,
            shw.gpu_available ? "true" : "false", shw.gpu_backend, eglbl, shw.gpu_freq_div,
            eio, eback, edrm,
            shw.cpu_zone, shw.skin_zone,
            shw.bypass_supported ? "true" : "false", ecsw,
            shw.cur_limit_supported ? "true" : "false",
            (shw.cur_limit_mode == 1) ? "qcom_restrict" : ((shw.cur_limit_mode == 2) ? "sysfs_fcc" : "none"),
            shw.stock_charge_max_ua / 1000,
            shw.current_invert, shw.current_div,
            shw.kcal_available ? "true" : "false",
            shw.rro_available ? "true" : "false",
            shw.game_mode_supported ? "true" : "false",
            shw.game_downscale_supported ? "true" : "false",
            shw.soft_hib_native ? "true" : "false",
            scr ? "true" : "false", sbatt.capacity, est, sbatt.charging_enabled,
            sbatt.usb_online ? "true" : "false", eusb,
            sbatt.signed_ma, v_mv, sbatt.temp_c, ct, st);
        return 0;
    }

    if (mode_test_ipc) {
        g_test_ipc_mode = 1;
        signal(SIGPIPE, SIG_IGN);
        signal(SIGTERM, handle_sig);
        signal(SIGINT, handle_sig);
        if (pipe2(g_wake_pipe, O_NONBLOCK | O_CLOEXEC) != 0) {
            g_wake_pipe[0] = -1;
            g_wake_pipe[1] = -1;
        }
        if (pipe2(g_ipc_stop_pipe, O_NONBLOCK | O_CLOEXEC) != 0) {
            g_ipc_stop_pipe[0] = -1;
            g_ipc_stop_pipe[1] = -1;
        }
        FlowConfig tcfg;
        maybe_reload_config(&tcfg, 1);
        static HwCaps thw;
        init_hw_caps(&thw);
        g_hw_ptr = &thw;
        CpuLiveStats tcpu;
        memset(&tcpu, 0, sizeof(tcpu));
        read_cpu_live_stats(&tcpu, &thw);
        BatteryInfo tbatt;
        read_battery(&tbatt, &thw, 0);
        CycleState tcs;
        memset(&tcs, 0, sizeof(tcs));
        HealthTracker tht;
        memset(&tht, 0, sizeof(tht));
        GameSession tgs;
        memset(&tgs, 0, sizeof(tgs));
        BatterySaverState tbs;
        memset(&tbs, 0, sizeof(tbs));
        long mt = 0, ma = 0, st = 0, sf = 0;
        double stg = 0, sug = 0, sfg = 0;
        int spct = 0;
        read_mem_storage(&mt, &ma, &st, &sf, &stg, &sug, &sfg, &spct);
        double ct = read_cpu_temp(thw.cpu_zone);
        double stp = read_cpu_temp(thw.skin_zone);
        int scr = is_screen_on(&thw);
        const char *cst = tbatt.usb_online ? "charging" : "discharging";
        update_qs_snapshot(&tcfg, &tbatt, &tbs, &tgs, 0, cst);
        write_live_json(&thw, &tcpu, &tbatt, &tcs, &tht, &tgs, &tbs, 0, cst, ct, stp, scr,
                        mt, ma, st, sf, stg, sug, sfg, spct, 0, -1, -1);
        write_state_json(&thw, &tcpu, &tcfg, &tbatt, &tcs, &tht, &tgs, &tbs, 0, cst, ct, stp, scr,
                         mt, ma, st, sf, stg, sug, sfg, spct, 0, -1, -1);
        if (ipc_init_server() != 0) return 1;
        printf("{\"port\":%d,\"token\":\"%s\"}\n", g_ipc_port, g_ipc_token);
        fflush(stdout);
        ipc_server_loop();
        if (g_ipc_listen_fd >= 0) { close(g_ipc_listen_fd); g_ipc_listen_fd = -1; }
        {
            int sp1 = g_ipc_stop_pipe[1]; g_ipc_stop_pipe[1] = -1;
            if (sp1 >= 0) close(sp1);
            int sp0 = g_ipc_stop_pipe[0]; g_ipc_stop_pipe[0] = -1;
            if (sp0 >= 0) close(sp0);
            int wp1 = g_wake_pipe[1]; g_wake_pipe[1] = -1;
            if (wp1 >= 0) close(wp1);
            int wp0 = g_wake_pipe[0]; g_wake_pipe[0] = -1;
            if (wp0 >= 0) close(wp0);
        }
        return 0;
    }

    if (!mode_once && !mode_daemon) {
        fprintf(stderr, "Usage: %s [--version|--once|--daemon|--init-caps|--selftest-hw|--test-ipc]\n", argv[0]);
        return 1;
    }

    ensure_dir("/data/adb", 0755);
    ensure_dir(DATA_ROOT, 0755);
    ensure_dir(DATA_DIR, 0755);
    ensure_dir(RUN_DIR, 0755);
    ensure_dir(RT_DIR, 0755);
    chmod(RT_DIR, 0755);

    signal(SIGPIPE, SIG_IGN);
    if (pipe2(g_wake_pipe, O_NONBLOCK | O_CLOEXEC) != 0) {
        g_wake_pipe[0] = -1;
        g_wake_pipe[1] = -1;
    }

    int lock_fd = -1;
    if (mode_daemon) {
        /* Register signal handlers BEFORE writing PID_PATH so early boot SIGHUP cannot terminate daemon. */
        signal(SIGTERM, handle_sig);
        signal(SIGINT, handle_sig);
        signal(SIGHUP, handle_sighup);
        lock_fd = open(PID_PATH, O_CREAT | O_RDWR | O_CLOEXEC, 0644);
        if (lock_fd < 0) return 1;
        if (flock(lock_fd, LOCK_EX | LOCK_NB) != 0) {
            close(lock_fd);
            return 0;
        }
        if (ftruncate(lock_fd, 0) == 0) {
            dprintf(lock_fd, "%d\n", (int)getpid());
        }
        unlink(LEGACY_LIVE_JSON_PATH);
        unlink(LEGACY_STATE_JSON_PATH);
        unlink(LEGACY_TELEMETRY_JSON_PATH);
        unlink(LEGACY_WEBUI_OPEN_PATH);
        setsid();
        int null_fd = open("/dev/null", O_RDWR);
        if (null_fd >= 0) {
            dup2(null_fd, STDIN_FILENO);
            dup2(null_fd, STDOUT_FILENO);
            dup2(null_fd, STDERR_FILENO);
            if (null_fd > STDERR_FILENO) close(null_fd);
        }
    }

    FlowConfig cfg;
    GameList gl;
    memset(&gl, 0, sizeof(gl));
    maybe_reload_config(&cfg, 1);
    maybe_reload_gamelist(&gl, 1);

    static HwCaps hw;
    init_hw_caps(&hw);
    g_hw_ptr = &hw;
    if (mode_daemon) {
        pin_daemon_little_cpus(&hw);
        snapshot_stock_charge_cur(&hw);
        write_hw_caps_env(&hw);
        snapshot_stock_tuning(&hw);
        if (pipe2(g_ipc_stop_pipe, O_NONBLOCK | O_CLOEXEC) != 0) {
            g_ipc_stop_pipe[0] = -1;
            g_ipc_stop_pipe[1] = -1;
        }
        if (ipc_init_server() == 0) {
            sync_companion_ipc_file(1);
            if (pthread_create(&g_ipc_thread, NULL, ipc_server_thread_fn, NULL) == 0) {
                g_ipc_thread_started = 1;
            }
        }
        pthread_attr_t mattr;
        if (pthread_attr_init(&mattr) == 0) {
            pthread_attr_setdetachstate(&mattr, PTHREAD_CREATE_DETACHED);
            if (pthread_create(&g_meta_warmup_thread, &mattr, meta_warmup_thread_fn, NULL) == 0) {
                g_meta_warmup_started = 1;
            }
            pthread_attr_destroy(&mattr);
        }
    }

    BatteryInfo batt;
    read_battery(&batt, &hw, 0);

    CycleState cs;
    load_cycle_state(&cs, &batt);
    tel_load(&g_tel, &batt);

    HealthTracker ht;
    memset(&ht, 0, sizeof(ht));
    recompute_health_summary(&ht, batt.charge_full_design_uah > 0 ? batt.charge_full_design_uah / 1000 : 5020);
    load_health_state(&ht, &batt);

    GameSession gs;
    memset(&gs, 0, sizeof(gs));

    BatterySaverState bs;
    memset(&bs, 0, sizeof(bs));

    ChargeSessionState chs;
    load_charge_session(&chs, &batt);

    int cpu_zone = hw.cpu_zone;
    int skin_zone = hw.skin_zone;
    int cooldown_active = 0;
    int limit_pause_active = 0;
    int low_batt_override = 0;
    int daemon_modified_cur = 0;
    long last_applied_cur_ua = -1;
    int daemon_paused_charge = 0;
    int first_pass = 1;
    int prev_game_active = 0;
    int auto_sleep_active = 0;
    int prev_saver_active = 0;
    int prev_sleep_active = 0;

    struct timespec prev_boot, prev_mono;
    clock_gettime(CLOCK_BOOTTIME, &prev_boot);
    clock_gettime(CLOCK_MONOTONIC, &prev_mono);
    int prev_screen = is_screen_on(&hw);
    int64_t screen_off_boot = prev_screen ? 0 : get_boottime_sec();
    int hib_done_this_off = 0;
    int64_t hib_precheck_boot = 0;
    int prev_usb_for_bypass = batt.usb_online;
    int bypass_notif_state = -1;
    int bypass_notif_soc = -1;
    time_t last_bypass_ensure = 0;
    int saver_notif_state = -1;
    int saver_notif_soc = -1;
    time_t last_saver_ensure = 0;
    time_t last_ipc_sync = 0;
    int temp_warn_active = 0;
    double temp_warn_last_c = 0.0;
    time_t last_temp_warn_ts = 0;
    int full_100_notified = 0;
    time_t full_zero_since = 0;
    int limit_alert_notified = 0;
    time_t last_limit_alert_ts = 0;
    int thermal_guard_notified = 0;
    time_t last_home_retry_ts = 0;
    time_t last_stock_chg_chk = 0;
    int64_t last_rom_sync_boot = -100;
    time_t last_cycle_save = time(NULL);
    time_t last_tel_save = last_cycle_save;
    time_t last_tel_write = 0;
    time_t last_state_write = 0;
    time_t last_live_write = 0;
    time_t last_mem_read = 0;
    time_t last_clean_sched_chk = 0;
    time_t last_f2fs_gc_chk = 0;
    CpuLiveStats cpu_live;
    memset(&cpu_live, 0, sizeof(cpu_live));
    read_cpu_live_stats(&cpu_live, &hw);
    int64_t next_sleep_retry_boot = 0;
    int64_t next_doze_retry_boot = 0;
    int doze_backoff_idx = 0;
    int64_t last_doze_verify_boot = 0;
    int64_t prev_alarm_target = -1;
    int alarm_tfd = mode_daemon ? timerfd_create(CLOCK_BOOTTIME_ALARM, TFD_NONBLOCK | TFD_CLOEXEC) : -1;
    int prev_webui_fg = 0;
    long mem_total_mb = 0, mem_avail_mb = 0, swap_total_mb = 0, swap_free_mb = 0;
    double stor_total_gb = 0.0, stor_used_gb = 0.0, stor_free_gb = 0.0;
    int stor_pct = 0;
    AdblockSusfsPin adblock_pin = {-1, -1, 0, 0};

    if (!mode_once) {
        recover_stale_runtime_guards(&hw);
        if (access(SLEEP_SNAP_PATH, F_OK) == 0 && is_screen_on(&hw)) {
            run_quiet_cmd_tmo(CTL_BIN_PATH " sleep_exit", 45);
        }
        if (access(SAVER_SNAP_PATH, F_OK) == 0) {
            run_quiet_cmd_tmo(CTL_BIN_PATH " saver_restore", 30);
        }
    }
    time_t last_cur_verify_ts = 0;

    do {
        pthread_mutex_lock(&g_ipc_mu);
        unsigned long loop_reload_seq = g_cfg_reload_req_seq;
        int force_rl = (g_force_cfg_reload || loop_reload_seq > g_cfg_reload_done_seq) ? 1 : 0;
        pthread_mutex_unlock(&g_ipc_mu);
        g_force_cfg_reload = 0;
        if (mode_daemon && g_ipc_resync_req) {
            g_ipc_resync_req = 0;
            sync_companion_ipc_file(1);
            last_ipc_sync = time(NULL);
        }
        int cfg_changed = maybe_reload_config(&cfg, force_rl);
        int gamelist_changed = maybe_reload_gamelist(&gl, force_rl);
        if (!mode_once && !g_test_ipc_mode) {
            sync_adblock_susfs_pin(&cfg, &adblock_pin, ADB_SUSFS_MARK_PATH,
                                   ADB_SYS_HOSTS_PATH, ADB_LIVE_HOSTS_PATH,
                                   refresh_susfs_hosts_redirect);
        }
        if (force_rl) refresh_root_mgr_cache(1);
        read_battery(&batt, &hw, daemon_paused_charge);
        int64_t now_boot = get_boottime_sec();
        int screen_on = is_screen_on(&hw);
        if (screen_on) {
            screen_off_boot = 0;
            hib_done_this_off = 0;
            hib_precheck_boot = 0;
            next_sleep_retry_boot = 0;
            next_doze_retry_boot = 0;
            doze_backoff_idx = 0;
            last_doze_verify_boot = 0;
        } else if (prev_screen || screen_off_boot == 0) {
            screen_off_boot = now_boot;
            hib_done_this_off = 0;
            hib_precheck_boot = 0;
            next_sleep_retry_boot = 0;
            next_doze_retry_boot = 0;
            doze_backoff_idx = 0;
            last_doze_verify_boot = 0;
        }
        if (batt.usb_online) {
            next_sleep_retry_boot = 0;
            next_doze_retry_boot = 0;
            doze_backoff_idx = 0;
            last_doze_verify_boot = 0;
        }
        double cpu_temp = read_cpu_temp(cpu_zone);
        double skin_temp = read_cpu_temp(skin_zone);
        int skin_ok = (skin_zone >= 0 && skin_temp > 10.0);

        struct timespec cur_boot, cur_mono;
        clock_gettime(CLOCK_BOOTTIME, &cur_boot);
        clock_gettime(CLOCK_MONOTONIC, &cur_mono);
        double wall_dt = timespec_diff_sec(&cur_boot, &prev_boot);
        double awake_dt = timespec_diff_sec(&cur_mono, &prev_mono);
        if (wall_dt < 0.0) wall_dt = 0.0;
        if (awake_dt < 0.0) awake_dt = 0.0;
        double deep_dt = wall_dt - awake_dt;
        if (deep_dt < 0.0) deep_dt = 0.0;

        /* Track unplugged discharge cycle */
        if (batt.usb_online) {
            if (!cs.was_plugged) {
                cs.plug_start_soc = batt.capacity;
                cs.peak_plugged_soc = batt.capacity;
            }
            if (batt.capacity > cs.peak_plugged_soc) cs.peak_plugged_soc = batt.capacity;
            cs.was_plugged = 1;
            cs.has_prev_uah = 0;
        } else {
            if (cs.was_plugged) {
                int gained = cs.peak_plugged_soc - cs.plug_start_soc;
                if (gained >= 10) {
                    archive_cycle_state(&cs, &ht, &batt, cs.plug_start_soc);
                    cs.start_ts = time(NULL);
                    cs.start_soc = batt.capacity;
                    cs.sot_sec = 0;
                    cs.screen_off_sec = 0;
                    cs.deep_sleep_sec = 0;
                    cs.sot_ma_sum = 0;
                    cs.sot_samples = 0;
                    cs.off_ma_sum = 0;
                    cs.off_samples = 0;
                    cs.peak_temp_c = batt.temp_c;
                    cs.sot_uah = 0;
                    cs.sot_meas_sec = 0;
                    cs.off_uah = 0;
                    cs.off_meas_sec = 0;
                    cs.deep_uah = 0;
                    cs.deep_meas_sec = 0;
                    cs.off_since_uah_sec = 0;
                    cs.prev_charge_uah = 0;
                    cs.has_prev_uah = 0;
                }
                cs.was_plugged = 0;
                cs.plug_start_soc = batt.capacity;
                cs.peak_plugged_soc = batt.capacity;
                if (!mode_once) save_cycle_state(&cs, 1);
            }
            if (!cs.has_prev_uah) {
                if (batt.charge_counter_uah > 0) {
                    cs.prev_charge_uah = batt.charge_counter_uah;
                    cs.has_prev_uah = 1;
                }
            } else if (batt.charge_counter_uah > 0 && wall_dt > 0.0 && wall_dt < 86400.0) {
                long duah = cs.prev_charge_uah - batt.charge_counter_uah;
                if (duah >= 0 && duah < 2000000) {
                    if (prev_screen) {
                        cs.sot_uah += (double)duah;
                        cs.sot_meas_sec += wall_dt;
                    } else {
                        cs.off_since_uah_sec += wall_dt;
                        double win_sec = (cs.off_since_uah_sec > wall_dt) ? cs.off_since_uah_sec : wall_dt;
                        double win_ma = (duah > 0) ? (((double)duah / 1000.0) / (win_sec / 3600.0)) : 0.0;
                        double inst_ma = (duah > 0) ? (((double)duah / 1000.0) / (wall_dt / 3600.0)) : 0.0;
                        int is_ocv = (duah > 0) && ((duah >= 90000 && inst_ma > 120.0) || (win_ma > 180.0));
                        if (is_ocv) {
                            if (cs.sot_sec > 300.0) cs.sot_uah += (double)duah;
                        } else if (duah > 0) {
                            cs.off_uah += (double)duah;
                            if (deep_dt >= 20.0 && deep_dt >= wall_dt * 0.80) {
                                cs.deep_uah += (double)duah * (deep_dt / wall_dt);
                            }
                            cs.off_since_uah_sec = 0.0;
                        }
                        cs.off_meas_sec += wall_dt;
                        if (deep_dt >= 20.0 && deep_dt >= wall_dt * 0.80) {
                            cs.deep_meas_sec += deep_dt;
                        }
                    }
                    cs.prev_charge_uah = batt.charge_counter_uah;
                } else if (duah < 0 && duah >= -160000) {
                    /* Small OCV rebound: keep baseline synced and offset prior OCV settle */
                    if (!prev_screen && cs.sot_uah >= (double)(-duah)) {
                        cs.sot_uah += (double)duah;
                    }
                    cs.prev_charge_uah = batt.charge_counter_uah;
                } else if (duah < -160000 || duah >= 2000000) {
                    cs.prev_charge_uah = batt.charge_counter_uah;
                }
            }
            if (prev_screen) {
                cs.sot_sec += wall_dt;
                if (batt.signed_ma < 0 && batt.signed_ma > -10000) {
                    cs.sot_ma_sum += (-batt.signed_ma);
                    cs.sot_samples++;
                }
            } else {
                cs.screen_off_sec += wall_dt;
                cs.deep_sleep_sec += deep_dt;
                if (batt.signed_ma < 0 && batt.signed_ma > -10000) {
                    cs.off_ma_sum += (-batt.signed_ma);
                    cs.off_samples++;
                }
            }
            if (batt.temp_c > cs.peak_temp_c) cs.peak_temp_c = batt.temp_c;
        }

        /* Single top-app scan per tick (combines Game Booster + WebUI foreground detection) */
        TopAppState top_app;
        if (screen_on) {
            scan_top_app_state(&gl, &hw, (!mode_once && cfg.game_booster_enabled), &top_app);
        } else {
            memset(&top_app, 0, sizeof(top_app));
            top_app.game_uid = -1;
        }

        /* Auto Game Booster V2 */
        if (!mode_once) {
            if (cfg.game_booster_enabled) {
                if (screen_on) {
                    gs.screen_off_ticks = 0;
                    gs.screen_off_since = 0;
                    if (top_app.game_found) {
                        gs.miss_ticks = 0;
                        if (!gs.active) {
                            if (bs.active) exit_battery_saver(&bs, &hw);
                            enter_game_boost(&gs, &cfg, &hw, top_app.game_pkg, top_app.game_prof, top_app.game_uid, batt.temp_c, skin_ok, skin_temp);
                        } else if (strcmp(gs.pkg, top_app.game_pkg) != 0) {
                            exit_game_boost(&gs, &hw);
                            if (bs.active) exit_battery_saver(&bs, &hw);
                            enter_game_boost(&gs, &cfg, &hw, top_app.game_pkg, top_app.game_prof, top_app.game_uid, batt.temp_c, skin_ok, skin_temp);
                        } else if (cfg_changed || gamelist_changed) {
                            char new_prof[24];
                            resolve_game_profile(&cfg, top_app.game_prof, new_prof, sizeof(new_prof));
                            if (strcmp(gs.profile, new_prof) != 0) {
                                snprintf(gs.profile, sizeof(gs.profile), "%s", new_prof);
                                if (gs.thermal_stage == 0) {
                                    apply_game_boost_stage0(gs.profile, &gs, &hw);
                                }
                            }
                        }
                    } else if (gs.active) {
                        gs.miss_ticks++;
                        if (gs.miss_ticks >= 3) exit_game_boost(&gs, &hw);
                    }
                    if (gs.active) {
                        gs.active_ticks++;
                        if (gs.active_ticks == 3 && gs.thermal_stage == 0) {
                            apply_game_ddr_l3(gs.profile, &hw);
                        }
                        if (cfg.game_net_boost && !gs.net_boost_active && gs.game_uid >= 10000) {
                            char ncmd[192];
                            snprintf(ncmd, sizeof(ncmd), CTL_BIN_PATH " game_net_enter %d", gs.game_uid);
                            if (run_quiet_cmd_tmo(ncmd, 15) == 0) gs.net_boost_active = 1;
                        } else if (!cfg.game_net_boost && gs.net_boost_active) {
                            run_quiet_cmd_tmo(CTL_BIN_PATH " game_net_exit", 15);
                            gs.net_boost_active = 0;
                        }

                        int normal_charging = (batt.usb_online && batt.charging_enabled == 1 &&
                                               !daemon_paused_charge &&
                                               !(hw.bypass_supported && (cfg.bypass_charging || cfg.auto_bypass_game)));
                        if (!cfg.game_thermal_unlock) {
                            if (gs.thermal_unlocked) restore_game_thermal_unlock(&gs);
                            gs.thermal_unlock_tripped = 0;
                        } else {
                            if (is_thermal_failsafe_tripped(batt.temp_c, skin_ok, skin_temp, normal_charging)) {
                                gs.thermal_unlock_tripped = 1;
                                if (gs.thermal_unlocked) restore_game_thermal_unlock(&gs);
                                if (gs.thermal_stage < 2) {
                                    apply_game_thermal_stage2(&gs, &hw);
                                    gs.thermal_stage = 2;
                                }
                            } else if (gs.thermal_unlock_tripped) {
                                if (is_thermal_failsafe_cleared(batt.temp_c, skin_ok, skin_temp, normal_charging)) {
                                    gs.thermal_unlock_tripped = 0;
                                    if (gs.thermal_stage > 0) {
                                        apply_game_boost_stage0(gs.profile, &gs, &hw);
                                        gs.thermal_stage = 0;
                                    }
                                    engage_game_thermal_unlock(&gs, &hw);
                                }
                            } else {
                                if (gs.thermal_stage > 0) {
                                    apply_game_boost_stage0(gs.profile, &gs, &hw);
                                    gs.thermal_stage = 0;
                                }
                                if (!gs.thermal_unlocked) engage_game_thermal_unlock(&gs, &hw);
                            }
                        }

                        if (!cfg.game_thermal_unlock || gs.thermal_unlock_tripped) {
                            if (gs.thermal_stage < 2 &&
                                (batt.temp_c >= 43.0 || (skin_ok && skin_temp >= 49.0))) {
                                apply_game_thermal_stage2(&gs, &hw);
                                gs.thermal_stage = 2;
                            } else if (gs.thermal_stage == 0 &&
                                       (batt.temp_c >= 41.5 || (skin_ok && skin_temp >= 46.5))) {
                                apply_game_thermal_stage1(&gs, &hw);
                                gs.thermal_stage = 1;
                            } else if (gs.thermal_stage == 2 && !gs.thermal_unlock_tripped &&
                                       (batt.temp_c <= 41.0 && (!skin_ok || skin_temp <= 46.5))) {
                                apply_game_thermal_stage1(&gs, &hw);
                                gs.thermal_stage = 1;
                            } else if (gs.thermal_stage == 1 && !gs.thermal_unlock_tripped &&
                                       (batt.temp_c <= 39.5 && (!skin_ok || skin_temp <= 44.5))) {
                                apply_game_boost_stage0(gs.profile, &gs, &hw);
                                gs.thermal_stage = 0;
                            }
                        }
                    }
                } else if (gs.active) {
                    time_t now_gs = time(NULL);
                    if (gs.screen_off_since == 0) gs.screen_off_since = now_gs;
                    gs.screen_off_ticks++;
                    if (now_gs - gs.screen_off_since >= 5) exit_game_boost(&gs, &hw);
                }
            } else if (gs.active) {
                exit_game_boost(&gs, &hw);
            }

            /* Scheduled Auto-Sleep Mode (yields to USB charging, active games, and screen on) */
            time_t now_sleep = time(NULL);
            int in_sleep_win = (cfg.auto_sleep_enabled && !batt.usb_online && !gs.active && !screen_on &&
                                is_in_sleep_window(now_sleep, cfg.auto_sleep_start, cfg.auto_sleep_end));
            if (auto_sleep_active && !in_sleep_win) {
                run_quiet_cmd_tmo(CTL_BIN_PATH " sleep_exit", 45);
                auto_sleep_active = 0;
            } else if (!auto_sleep_active && in_sleep_win &&
                       screen_off_boot > 0 && (now_boot - screen_off_boot) >= 180 &&
                       now_boot >= next_sleep_retry_boot) {
                int s_rc = run_quiet_cmd_tmo(cfg.auto_sleep_radios ? (CTL_BIN_PATH " sleep_enter 1")
                                                                   : (CTL_BIN_PATH " sleep_enter 0"), 45);
                if (s_rc == 0) {
                    auto_sleep_active = 1;
                } else {
                    next_sleep_retry_boot = now_boot + 300;
                }
            }

            /* Battery Saver Mode & Aggressive Doze (yields to USB charging & active games) */
            int want_saver = (!batt.usb_online) && !gs.active &&
                             (auto_sleep_active || cfg.battery_saver_enabled ||
                              (cfg.battery_saver_auto_enabled && batt.capacity <= cfg.battery_saver_auto_pct));
            const char *eff_saver_level = auto_sleep_active ? "extreme" : cfg.battery_saver_level;
            if (want_saver) {
                if (!bs.active || strcmp(bs.applied_level, eff_saver_level) != 0) {
                    enter_battery_saver(&bs, eff_saver_level, &hw);
                } else if (strcmp(bs.applied_level, "daily") == 0 && bs.applied_boot_s > 0 &&
                           (now_boot - bs.applied_boot_s) >= 43200) {
                    run_quiet_cmd(CTL_BIN_PATH " saver_apply daily");
                    bs.applied_boot_s = now_boot;
                }
            } else if (bs.active) {
                exit_battery_saver(&bs, &hw);
            }

            if (!auto_sleep_active) {
                if (bs.active && cfg.battery_saver_agg_doze && !screen_on && !batt.usb_online) {
                    if (!bs.doze_forced && screen_off_boot > 0 &&
                        (now_boot - screen_off_boot) >= 180 &&
                        now_boot >= next_doze_retry_boot) {
                        int drc = run_quiet_cmd_tmo(CTL_BIN_PATH " doze_enter", 20);
                        if (drc == 0) {
                            bs.doze_forced = 1;
                            doze_backoff_idx = 0;
                            next_doze_retry_boot = 0;
                            last_doze_verify_boot = now_boot;
                        } else {
                            static const int doze_bo[4] = {300, 900, 1800, 3600};
                            int ws = doze_bo[doze_backoff_idx < 4 ? doze_backoff_idx : 3];
                            if (doze_backoff_idx < 3) doze_backoff_idx++;
                            next_doze_retry_boot = now_boot + ws;
                        }
                    } else if (bs.doze_forced && (now_boot - last_doze_verify_boot) >= 300) {
                        int dst = is_deviceidle_deep_active();
                        last_doze_verify_boot = now_boot;
                        if (dst == 0) {
                            bs.doze_forced = 0;
                            next_doze_retry_boot = now_boot + 300;
                            doze_backoff_idx = 1;
                        }
                    }
                } else if (bs.doze_forced) {
                    run_quiet_cmd_tmo(CTL_BIN_PATH " doze_exit", 15);
                    bs.doze_forced = 0;
                    last_doze_verify_boot = 0;
                }
            } else if (bs.doze_forced) {
                bs.doze_forced = 0;
                last_doze_verify_boot = 0;
            }

            /* Flow Hibernator Auto-Trigger on Screen Off (Native C detached worker, skip Android-frozen hot RAM apps) */
            if (!screen_on && cfg.hibernator_enabled && !hib_done_this_off && screen_off_boot > 0) {
                if ((now_boot - screen_off_boot) >= (int64_t)cfg.hibernator_delay_min * 60) {
                    if (count_noncomment_lines_cached(HIBLIST_PATH) > 0) {
                        FlowConfig *hcfg = malloc(sizeof(FlowConfig));
                        if (hcfg) {
                            *hcfg = cfg;
                            pthread_t hth;
                            pthread_attr_t hattr;
                            int spawned = 0;
                            if (pthread_attr_init(&hattr) == 0) {
                                pthread_attr_setdetachstate(&hattr, PTHREAD_CREATE_DETACHED);
                                if (pthread_create(&hth, &hattr, auto_hib_thread_fn, hcfg) == 0) {
                                    spawned = 1;
                                }
                                pthread_attr_destroy(&hattr);
                            }
                            if (!spawned) free(hcfg);
                        }
                    }
                    hib_done_this_off = 1;
                }
            }
        }

        /* Auto-disable manual Bypass if USB is unplugged and setting is enabled */
        if (!mode_once && cfg.bypass_auto_off_unplug &&
            prev_usb_for_bypass && !batt.usb_online && cfg.bypass_charging) {
            cfg.bypass_charging = 0;
            cfg_changed = 1;
            run_quiet_cmd(CTL_BIN_PATH " set_conf bypass_charging 0");
        }

        int full_once = (access(FULL_ONCE_PATH, F_OK) == 0);
        if (!mode_once && prev_usb_for_bypass && !batt.usb_online && full_once) {
            unlink(FULL_ONCE_PATH);
            full_once = 0;
        }

        /* Charging & Bypass Controller */
        const char *charge_state = "discharging";
        int want_charge = 1;
        int wrote_chg_hw = 0;
        int stock_chg_raised = 0;
        if (batt.capacity <= 5) low_batt_override = 1;
        else if (batt.capacity >= 8) low_batt_override = 0;

        int eff_resume = cfg.charge_limit_resume;
        if (eff_resume >= cfg.charge_limit_stop) {
            eff_resume = cfg.charge_limit_stop - 2;
        }
        if (cfg_changed && limit_pause_active && batt.capacity < cfg.charge_limit_stop) {
            limit_pause_active = 0;
            if (!mode_once && limit_alert_notified) {
                run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_limit");
                limit_alert_notified = 0;
            }
        }

        if (!batt.usb_online || low_batt_override) {
            cooldown_active = 0;
            limit_pause_active = 0;
            want_charge = 1;
            charge_state = batt.usb_online ? "charging" : "discharging";
            if (!batt.usb_online) {
                daemon_paused_charge = 0;
                last_applied_cur_ua = -1;
            }
            if (!mode_once && !is_bypass_test_active() && hw.bypass_supported && hw.chg_sw_path[0] && batt.charging_enabled != 1) {
                if (write_file_str(hw.chg_sw_path, hw.chg_sw_en) == 0) {
                    wrote_chg_hw = 1;
                    daemon_paused_charge = 0;
                }
            }
            if (!mode_once && !batt.usb_online &&
                (daemon_modified_cur ||
                 (hw.cur_limit_mode == 1 && hw.cur_en_path[0] &&
                  read_file_long(hw.cur_en_path, 0) == 1))) {
                restore_stock_charge_cur(&hw);
                daemon_modified_cur = 0;
                last_applied_cur_ua = -1;
                wrote_chg_hw = 1;
            }
        } else {
            if (!hw.bypass_supported) {
                cooldown_active = 0;
                limit_pause_active = 0;
                want_charge = 1;
                charge_state = "charging";
            } else if (cfg.bypass_charging || (gs.active && cfg.auto_bypass_game)) {
                want_charge = 0;
                charge_state = "bypass";
            } else {
                if (cfg.charge_temp_limit_enabled) {
                    if (batt.temp_c >= cfg.charge_temp_limit_c) cooldown_active = 1;
                    else if (batt.temp_c <= cfg.charge_temp_limit_c - 3.0) cooldown_active = 0;
                } else {
                    cooldown_active = 0;
                }

                if (cfg.charge_limit_enabled && !full_once) {
                    if (batt.capacity >= cfg.charge_limit_stop) limit_pause_active = 1;
                    else if (batt.capacity <= eff_resume) limit_pause_active = 0;
                } else {
                    limit_pause_active = 0;
                }

                if (cooldown_active) {
                    want_charge = 0;
                    charge_state = "thermal_cooldown";
                } else if (limit_pause_active) {
                    want_charge = 0;
                    charge_state = "limit_reached";
                } else {
                    want_charge = 1;
                    charge_state = "charging";
                }
            }

            if (!mode_once && !is_bypass_test_active()) {
                if (hw.bypass_supported && hw.chg_sw_path[0]) {
                    if (batt.charging_enabled != want_charge) {
                        if (write_file_str(hw.chg_sw_path, want_charge ? hw.chg_sw_en : hw.chg_sw_dis) == 0) {
                            wrote_chg_hw = 1;
                            daemon_paused_charge = (want_charge == 0);
                        }
                    } else {
                        daemon_paused_charge = (want_charge == 0);
                    }
                } else {
                    daemon_paused_charge = 0;
                }
                if (want_charge == 0) {
                    last_applied_cur_ua = -1;
                }
                if (want_charge == 1 && hw.cur_limit_supported && hw.cur_max_path[0]) {
                    if (cfg.charge_current_limit_ma > 0) {
                        if (hw.cur_limit_mode == 1 || !daemon_modified_cur) {
                            if (snapshot_stock_charge_cur(&hw)) {
                                write_hw_caps_env(&hw);
                                stock_chg_raised = 1;
                            }
                        }
                        long ma = cfg.charge_current_limit_ma;
                        if (ma < 500) ma = 500;
                        if (hw.cur_limit_mode == 1) {
                            if (ma > 12000) ma = 12000;
                        } else {
                            long stock_ua = hw.stock_charge_max_ua;
                            if (stock_ua < STOCK_CHG_MIN_UA) stock_ua = read_stock_charge_cur_ua();
                            long max_ma = (stock_ua >= STOCK_CHG_MIN_UA) ? (stock_ua / 1000) : 12000;
                            if (max_ma < 500) max_ma = 500;
                            if (ma > max_ma) ma = max_ma;
                        }
                        long ua = ma * 1000;
                        time_t now_cur = time(NULL);
                        int need_cur_write = (ua != last_applied_cur_ua);
                        if (!need_cur_write && (now_cur - last_cur_verify_ts >= 10)) {
                            long cur_now = read_file_long(hw.cur_max_path, -1);
                            if (cur_now >= 0 && cur_now != ua) need_cur_write = 1;
                            if (hw.cur_limit_mode == 1 && hw.cur_en_path[0]) {
                                long en_now = read_file_long(hw.cur_en_path, -1);
                                if (en_now != 1) need_cur_write = 1;
                            }
                            last_cur_verify_ts = now_cur;
                        }
                        if (need_cur_write) {
                            int ok_cur = (write_file_long(hw.cur_max_path, ua) == 0);
                            int ok_en = 1;
                            if (ok_cur && hw.cur_limit_mode == 1 && hw.cur_en_path[0]) {
                                ok_en = (write_file_long(hw.cur_en_path, 1) == 0);
                            }
                            if (ok_cur && ok_en) {
                                wrote_chg_hw = 1;
                                last_applied_cur_ua = ua;
                                daemon_modified_cur = 1;
                            }
                            last_cur_verify_ts = now_cur;
                        }
                    } else if (daemon_modified_cur ||
                               (hw.cur_limit_mode == 1 && hw.cur_en_path[0] &&
                                read_file_long(hw.cur_en_path, 0) == 1)) {
                        restore_stock_charge_cur(&hw);
                        daemon_modified_cur = 0;
                        last_applied_cur_ua = -1;
                        wrote_chg_hw = 1;
                    }
                }
            }
        }

        int webui_fg = screen_on ? top_app.webui_fg : 0;
        int health_recorded = 0;
        if (!mode_once) {
            if (webui_fg && !prev_webui_fg) {
                if (now_boot - last_rom_sync_boot >= 10) {
                    run_quiet_cmd_tmo(CTL_BIN_PATH " sync_rom_tweaks", 10);
                    last_rom_sync_boot = get_boottime_sec();
                    if (maybe_reload_config(&cfg, 1)) cfg_changed = 1;
                }
            }
            health_recorded = update_health_tracker(&ht, &batt, want_charge == 0, wall_dt);
            maybe_apply_pending_overlay(screen_on, webui_fg);
        }

        if (!mode_once && wrote_chg_hw) {
            read_battery(&batt, &hw, daemon_paused_charge);
        }
        int chg_recorded = 0;
        if (!mode_once) {
            chg_recorded = update_charge_session(&chs, &batt, charge_state, wall_dt);
        }
        time_t now = time(NULL);
        int fired_charge_alert_this_tick = 0;
        if (!mode_once) {
            if (!cfg.temp_warn_enabled) {
                if (temp_warn_active) {
                    run_quiet_cmd(CTL_BIN_PATH " notify_temp_warn clear");
                    temp_warn_active = 0;
                }
            } else if (batt.temp_c >= cfg.temp_warn_c) {
                if (!temp_warn_active ||
                    (now - last_temp_warn_ts >= 300 && batt.temp_c >= temp_warn_last_c + 2.0)) {
                    char wcmd[192];
                    snprintf(wcmd, sizeof(wcmd), CTL_BIN_PATH " notify_temp_warn alert %.1f %.1f %.0f",
                             batt.temp_c, cpu_temp, cfg.temp_warn_c);
                    run_quiet_cmd(wcmd);
                    temp_warn_active = 1;
                    temp_warn_last_c = batt.temp_c;
                    last_temp_warn_ts = now;
                }
            } else if (temp_warn_active && batt.temp_c <= cfg.temp_warn_c - 2.5) {
                run_quiet_cmd(CTL_BIN_PATH " notify_temp_warn clear");
                temp_warn_active = 0;
            }

            /* Full 100% & Charge Limit Reached Alert Notifications */
            if (!batt.usb_online) {
                if (full_100_notified) {
                    run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_full");
                    full_100_notified = 0;
                }
                full_zero_since = 0;
                if (limit_alert_notified) {
                    run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_limit");
                    limit_alert_notified = 0;
                }
                last_limit_alert_ts = 0;
                if (thermal_guard_notified) {
                    run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_thermal_guard");
                    thermal_guard_notified = 0;
                }
            } else {
                if (batt.capacity <= 96) {
                    if (full_100_notified) {
                        run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_full");
                        full_100_notified = 0;
                    }
                    full_zero_since = 0;
                }
                if (!cfg.charge_full_notify) {
                    if (full_100_notified) {
                        run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_full");
                        full_100_notified = 0;
                    }
                    full_zero_since = 0;
                } else if (!full_100_notified && strcmp(charge_state, "charging") == 0 &&
                           want_charge == 1 && batt.capacity >= 100) {
                    int full_curr_ok = (batt.charge_done == 1)
                                           ? (batt.signed_ma <= 35 && batt.signed_ma >= -35)
                                           : (batt.signed_ma <= 5 && batt.signed_ma >= -25);
                    if (full_curr_ok) {
                        if (full_zero_since == 0) full_zero_since = now;
                        time_t need_sec = (batt.charge_done == 1) ? 5 : 12;
                        if (now - full_zero_since >= need_sec) {
                            char acmd[192];
                            snprintf(acmd, sizeof(acmd), CTL_BIN_PATH " notify_charge_alert full %d %ld",
                                     batt.capacity, batt.signed_ma);
                            run_quiet_cmd(acmd);
                            full_100_notified = 1;
                            fired_charge_alert_this_tick = 1;
                        }
                    } else if (batt.signed_ma > (batt.charge_done == 1 ? 45 : 10)) {
                        full_zero_since = 0;
                    }
                } else if (strcmp(charge_state, "charging") != 0 || want_charge == 0) {
                    full_zero_since = 0;
                }

                int in_game_bypass = (strcmp(charge_state, "bypass") == 0 && gs.active && cfg.auto_bypass_game);
                if (!cfg.charge_limit_notify || !cfg.charge_limit_enabled || full_once ||
                    batt.capacity <= eff_resume ||
                    (strcmp(charge_state, "limit_reached") != 0 && !in_game_bypass)) {
                    if (limit_alert_notified) {
                        run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_limit");
                        limit_alert_notified = 0;
                    }
                } else if (cfg.charge_limit_notify && cfg.charge_limit_enabled && !full_once &&
                           !limit_alert_notified && strcmp(charge_state, "limit_reached") == 0 &&
                           batt.capacity >= cfg.charge_limit_stop &&
                           (last_limit_alert_ts == 0 || (now - last_limit_alert_ts >= 300))) {
                    char acmd[192];
                    snprintf(acmd, sizeof(acmd), CTL_BIN_PATH " notify_charge_alert limit %d %ld %d",
                             batt.capacity, batt.signed_ma, cfg.charge_limit_stop);
                    run_quiet_cmd(acmd);
                    limit_alert_notified = 1;
                    last_limit_alert_ts = now;
                    fired_charge_alert_this_tick = 1;
                }

                if (!cfg.charge_temp_limit_enabled || strcmp(charge_state, "thermal_cooldown") != 0) {
                    if (thermal_guard_notified) {
                        run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_thermal_guard");
                        thermal_guard_notified = 0;
                    }
                } else if (!thermal_guard_notified) {
                    char acmd[192];
                    snprintf(acmd, sizeof(acmd), CTL_BIN_PATH " notify_charge_alert thermal_guard %.1f %.0f %d",
                             batt.temp_c, cfg.charge_temp_limit_c, batt.capacity);
                    run_quiet_cmd(acmd);
                    thermal_guard_notified = 1;
                    fired_charge_alert_this_tick = 1;
                }
            }
        }
        if (!mode_once && hw.cur_limit_supported &&
            (hw.cur_limit_mode == 1 || !daemon_modified_cur) &&
            (webui_fg || last_stock_chg_chk == 0 || (now - last_stock_chg_chk >= 30))) {
            last_stock_chg_chk = now;
            if (snapshot_stock_charge_cur(&hw)) {
                write_hw_caps_env(&hw);
                stock_chg_raised = 1;
            }
        }
        if (!mode_once && !is_valid_home_launcher(hw.home_launcher) &&
            (last_home_retry_ts == 0 || (now - last_home_retry_ts >= 15))) {
            char tmp_home[MAX_PKG_LEN] = {0}, tmp_ime[MAX_PKG_LEN] = {0};
            detect_home_and_ime(tmp_home, sizeof(tmp_home), tmp_ime, sizeof(tmp_ime));
            last_home_retry_ts = now;
            if (is_valid_home_launcher(tmp_home)) {
                snprintf(hw.home_launcher, sizeof(hw.home_launcher), "%s", tmp_home);
                if (!hw.ime_pkg[0] && tmp_ime[0]) {
                    snprintf(hw.ime_pkg, sizeof(hw.ime_pkg), "%s", tmp_ime);
                }
                pthread_mutex_lock(&g_cache_mu);
                snprintf(g_dyn_home, sizeof(g_dyn_home), "%s", hw.home_launcher);
                if (!g_dyn_ime[0] && hw.ime_pkg[0]) {
                    snprintf(g_dyn_ime, sizeof(g_dyn_ime), "%s", hw.ime_pkg);
                }
                g_dyn_hi_ts = now;
                pthread_mutex_unlock(&g_cache_mu);
                write_hw_caps_env(&hw);
            }
        }
        if (!mode_once && !is_bypass_test_active()) {
            if (!fired_charge_alert_this_tick) {
                sync_bypass_notification(&cfg, &batt, &gs, charge_state, screen_on, now,
                                         &bypass_notif_state, &bypass_notif_soc,
                                         &last_bypass_ensure);
            }
            sync_saver_notification(&batt, &bs, auto_sleep_active, gs.active, screen_on, now,
                                    &saver_notif_state, &saver_notif_soc,
                                    &last_saver_ensure);
        }
        if (mode_daemon && (g_ipc_resync_req || (screen_on && now - last_ipc_sync >= 15))) {
            int f_sync = g_ipc_resync_req ? 1 : 0;
            g_ipc_resync_req = 0;
            sync_companion_ipc_file(f_sync);
            last_ipc_sync = now;
        }

        int usb_switched = (batt.usb_online != prev_usb_for_bypass);
        if (!mode_once || g_tel.chg.coarse_count == 0 || g_tel.dis.coarse_count == 0) {
            tel_record(&g_tel, &batt, (long long)now);
        }
        long eta_sec = -1;
        int eta_target = -1;
        compute_eta(&g_tel, &cfg, &batt, &ht, &cs, charge_state, full_once, (long long)now, &eta_sec, &eta_target);

        if (mode_once || first_pass || webui_fg || (now - last_mem_read >= 5)) {
            read_mem_storage(&mem_total_mb, &mem_avail_mb, &swap_total_mb, &swap_free_mb,
                             &stor_total_gb, &stor_used_gb, &stor_free_gb, &stor_pct);
            last_mem_read = now;
        }

        int game_transition = (gs.active != prev_game_active) || cfg_changed;
        int saver_transition = (bs.active != prev_saver_active) || (auto_sleep_active != prev_sleep_active);
        update_qs_snapshot(&cfg, &batt, &bs, &gs, auto_sleep_active, charge_state);

        if (mode_once || first_pass || usb_switched || cfg_changed || game_transition || saver_transition ||
            (screen_on && (webui_fg || (now - last_live_write >= 5))) ||
            (!screen_on && (now - last_live_write >= 30))) {
            if (mode_once || first_pass || (screen_on && webui_fg)) {
                read_cpu_live_stats(&cpu_live, &hw);
            }
            write_live_json(&hw, &cpu_live, &batt, &cs, &ht, &gs, &bs, auto_sleep_active, charge_state, cpu_temp, skin_temp, screen_on,
                            mem_total_mb, mem_avail_mb, swap_total_mb, swap_free_mb,
                            stor_total_gb, stor_used_gb, stor_free_gb, stor_pct,
                            full_once, eta_sec, eta_target);
            last_live_write = now;
        }
        if (mode_once || first_pass || usb_switched || cfg_changed ||
            (webui_fg && (!prev_webui_fg || (now - last_tel_write >= 6)))) {
            write_telemetry_json(&g_tel, &batt, charge_state, eta_sec, eta_target);
            last_tel_write = now;
        }
        if (mode_once || first_pass || force_rl || cfg_changed || gamelist_changed || health_recorded || chg_recorded ||
            game_transition || saver_transition || usb_switched || stock_chg_raised ||
            (webui_fg && (!prev_webui_fg || (now - last_state_write >= 5))) ||
            (screen_on && (now - last_state_write >= 30))) {
            write_state_json(&hw, &cpu_live, &cfg, &batt, &cs, &ht, &gs, &bs, auto_sleep_active, charge_state,
                             cpu_temp, skin_temp, screen_on,
                             mem_total_mb, mem_avail_mb, swap_total_mb, swap_free_mb,
                             stor_total_gb, stor_used_gb, stor_free_gb, stor_pct,
                             full_once, eta_sec, eta_target);
            last_state_write = now;
            if (loop_reload_seq > 0) {
                pthread_mutex_lock(&g_ipc_mu);
                if (loop_reload_seq > g_cfg_reload_done_seq) g_cfg_reload_done_seq = loop_reload_seq;
                pthread_mutex_unlock(&g_ipc_mu);
            }
        }
        first_pass = 0;
        prev_webui_fg = webui_fg;
        prev_game_active = gs.active;

        int force_state_save = (mode_once || usb_switched || screen_on != prev_screen);
        if (force_state_save || (now - last_cycle_save >= 60)) {
            int steady_plugged = (!force_state_save && batt.usb_online &&
                                  (strcmp(charge_state, "charging") != 0 ||
                                   (batt.signed_ma >= -30 && batt.signed_ma <= 30)));
            save_cycle_state(&cs, force_state_save);
            if (!mode_once && chs.active) save_charge_session(&chs, force_state_save, steady_plugged);
            if (!mode_once && ht.active) save_health_state(&ht, force_state_save);
            last_cycle_save = now;
        }
        if (!mode_once && (usb_switched || now - last_tel_save >= 900)) {
            tel_save(&g_tel);
            last_tel_save = now;
        }
        prev_saver_active = bs.active;
        prev_sleep_active = auto_sleep_active;

        if (!mode_once && cfg.clean_sched_enabled && !screen_on &&
            batt.usb_online && batt.capacity >= 50 &&
            (now - last_clean_sched_chk >= 3600)) {
            last_clean_sched_chk = now;
            long long lc_ts = 0;
            char lc_buf[64];
            if (read_file_str(CLEAN_LAST_PATH, lc_buf, sizeof(lc_buf)) == 0) {
                sscanf(lc_buf, "%lld", &lc_ts);
            }
            if (lc_ts <= 0 ||
                (now > (time_t)lc_ts && (now - (time_t)lc_ts) >= (time_t)cfg.clean_sched_days * 86400)) {
                pthread_t cth;
                pthread_attr_t cattr;
                if (pthread_attr_init(&cattr) == 0) {
                    pthread_attr_setdetachstate(&cattr, PTHREAD_CREATE_DETACHED);
                    pthread_create(&cth, &cattr, sched_clean_thread_fn, NULL);
                    pthread_attr_destroy(&cattr);
                }
            }
        }

        if (!mode_once && hw.f2fs_available && cfg.f2fs_idle_gc_enabled && !screen_on &&
            batt.usb_online && batt.capacity >= 50 && batt.temp_c < 41.0 &&
            (now - last_f2fs_gc_chk >= 3600)) {
            last_f2fs_gc_chk = now;
            long long lgc_ts = 0;
            char lgc_buf[64];
            if (read_file_str(F2FS_GC_LAST_PATH, lgc_buf, sizeof(lgc_buf)) == 0) {
                sscanf(lgc_buf, "%lld", &lgc_ts);
            }
            if (lgc_ts <= 0 || (now > (time_t)lgc_ts && (now - (time_t)lgc_ts) >= 86400)) {
                pthread_t gth;
                pthread_attr_t gattr;
                if (pthread_attr_init(&gattr) == 0) {
                    pthread_attr_setdetachstate(&gattr, PTHREAD_CREATE_DETACHED);
                    pthread_create(&gth, &gattr, f2fs_idle_gc_thread_fn, NULL);
                    pthread_attr_destroy(&gattr);
                }
            }
        }

        prev_boot = cur_boot;
        prev_mono = cur_mono;
        prev_screen = screen_on;
        prev_usb_for_bypass = batt.usb_online;

        if (mode_once) break;

        pthread_mutex_lock(&g_ipc_mu);
        int pending_reload = (g_cfg_reload_req_seq > g_cfg_reload_done_seq);
        pthread_mutex_unlock(&g_ipc_mu);
        if (pending_reload) {
            if (g_wake_pipe[0] >= 0) {
                char drain[64];
                while (read(g_wake_pipe[0], drain, sizeof(drain)) > 0) {
                }
            }
            continue;
        }

        int64_t next_alarm_boot = 0;
        if (!screen_on && screen_off_boot > 0) {
            if (!batt.usb_online && !gs.active && !auto_sleep_active && cfg.auto_sleep_enabled &&
                is_in_sleep_window(time(NULL), cfg.auto_sleep_start, cfg.auto_sleep_end)) {
                int64_t cand = screen_off_boot + 180;
                if (next_sleep_retry_boot > cand) cand = next_sleep_retry_boot;
                if (next_alarm_boot == 0 || cand < next_alarm_boot) next_alarm_boot = cand;
            }
            if (!auto_sleep_active && bs.active && cfg.battery_saver_agg_doze &&
                !batt.usb_online && !bs.doze_forced) {
                int64_t cand = screen_off_boot + 180;
                if (next_doze_retry_boot > cand) cand = next_doze_retry_boot;
                if (next_alarm_boot == 0 || cand < next_alarm_boot) next_alarm_boot = cand;
            }
            if (cfg.hibernator_enabled && !hib_done_this_off && cfg.hibernator_delay_min > 0) {
                if (count_noncomment_lines_cached(HIBLIST_PATH) == 0) {
                    hib_done_this_off = 1;
                } else {
                    if (hib_precheck_boot == 0 || (now_boot - hib_precheck_boot) >= 30 || cfg_changed) {
                        hib_precheck_boot = now_boot;
                        if (!has_unfrozen_hib_target()) {
                            hib_done_this_off = 1;
                        }
                    }
                    if (!hib_done_this_off) {
                        int64_t cand = screen_off_boot + (int64_t)cfg.hibernator_delay_min * 60;
                        if (next_alarm_boot == 0 || cand < next_alarm_boot) next_alarm_boot = cand;
                    }
                }
            }
        }
        arm_alarm_timerfd(alarm_tfd, next_alarm_boot, &prev_alarm_target);

        int pending_ov = (access(PENDING_OV_PATH, F_OK) == 0);
        int sleep_sec;
        if (pending_ov) {
            sleep_sec = 1;
        } else if (screen_on) {
            int need_fast_on = (webui_fg || gs.active || bs.active ||
                                cfg.bypass_charging || strcmp(charge_state, "bypass") == 0 ||
                                (batt.usb_online && cfg.charge_limit_enabled));
            sleep_sec = need_fast_on ? 1 : 2;
        } else {
            sleep_sec = (batt.usb_online || gs.active) ? 2 : ((auto_sleep_active || bs.doze_forced) ? 5 : 10);
        }
        struct pollfd pfds[2];
        nfds_t nfds = 0;
        int wake_idx = -1, tmr_idx = -1;
        if (g_wake_pipe[0] >= 0) {
            wake_idx = (int)nfds;
            pfds[nfds].fd = g_wake_pipe[0];
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }
        if (alarm_tfd >= 0) {
            tmr_idx = (int)nfds;
            pfds[nfds].fd = alarm_tfd;
            pfds[nfds].events = POLLIN;
            pfds[nfds].revents = 0;
            nfds++;
        }
        if (nfds > 0) {
            int prc = poll(pfds, nfds, sleep_sec * 1000);
            if (prc > 0) {
                if (wake_idx >= 0 && (pfds[wake_idx].revents & POLLIN)) {
                    char drain[64];
                    while (read(g_wake_pipe[0], drain, sizeof(drain)) > 0) {
                    }
                }
                if (tmr_idx >= 0 && (pfds[tmr_idx].revents & POLLIN)) {
                    uint64_t exp = 0;
                    while (read(alarm_tfd, &exp, sizeof(exp)) > 0) {
                    }
                    prev_alarm_target = 0;
                }
            }
        } else {
            struct timespec req = {sleep_sec, 0};
            while (!g_stop && nanosleep(&req, &req) == -1 && errno == EINTR) {
            }
        }
    } while (!g_stop);

    if (mode_daemon) {
        g_stop = 1;
        if (g_ipc_stop_pipe[1] >= 0) {
            char b = 1;
            ssize_t unused = write(g_ipc_stop_pipe[1], &b, 1);
            (void)unused;
        }
        if (g_ipc_thread_started) {
            pthread_join(g_ipc_thread, NULL);
            g_ipc_thread_started = 0;
        }
        for (int w = 0; w < 60; w++) {
            pthread_mutex_lock(&g_ipc_mu);
            int rem = g_ipc_workers;
            pthread_mutex_unlock(&g_ipc_mu);
            if (rem == 0) break;
            struct timespec req = {0, 50000000L};
            nanosleep(&req, NULL);
        }
        (void)g_meta_warmup_started;
        dirsz_cache_clear();
        if (g_ipc_listen_fd >= 0) { close(g_ipc_listen_fd); g_ipc_listen_fd = -1; }
        unlink(IPC_META_PATH);
        if (gs.active) exit_game_boost(&gs, &hw);
        if (hw.f2fs_available) write_f2fs_gc_urgent(&hw, 0);
        if (bs.doze_forced) {
            run_quiet_cmd_tmo(CTL_BIN_PATH " doze_exit", 15);
            bs.doze_forced = 0;
        }
        if (auto_sleep_active) run_quiet_cmd(CTL_BIN_PATH " sleep_exit");
        if (bs.active) exit_battery_saver(&bs, &hw);
        if (bypass_notif_state > 0) run_quiet_cmd(CTL_BIN_PATH " notify_bypass clear");
        if (saver_notif_state > 0) run_quiet_cmd(CTL_BIN_PATH " notify_saver clear");
        if (temp_warn_active) run_quiet_cmd(CTL_BIN_PATH " notify_temp_warn clear");
        if (full_100_notified || limit_alert_notified || thermal_guard_notified) run_quiet_cmd(CTL_BIN_PATH " notify_charge_alert clear_all");
        if (daemon_paused_charge && hw.bypass_supported && hw.chg_sw_path[0]) {
            write_file_str(hw.chg_sw_path, hw.chg_sw_en);
        }
        if (daemon_modified_cur) restore_stock_charge_cur(&hw);
        save_cycle_state(&cs, 1);
        if (chs.active) save_charge_session(&chs, 1, 0);
        if (ht.active) save_health_state(&ht, 1);
        tel_save(&g_tel);
        if (lock_fd >= 0) {
            flock(lock_fd, LOCK_UN);
            close(lock_fd);
        }
    }
    if (alarm_tfd >= 0) { close(alarm_tfd); alarm_tfd = -1; }
    close_adblock_susfs_pin(&adblock_pin);
    {
        int sp1 = g_ipc_stop_pipe[1]; g_ipc_stop_pipe[1] = -1;
        if (sp1 >= 0) close(sp1);
        int sp0 = g_ipc_stop_pipe[0]; g_ipc_stop_pipe[0] = -1;
        if (sp0 >= 0) close(sp0);
        int wp1 = g_wake_pipe[1]; g_wake_pipe[1] = -1;
        if (wp1 >= 0) close(wp1);
        int wp0 = g_wake_pipe[0]; g_wake_pipe[0] = -1;
        if (wp0 >= 0) close(wp0);
    }
    return 0;
}
