#include <linux/kmod.h>
#include <linux/pid.h>
#include <linux/slab.h>

#include "ops/op_spawn.h"
#include "ops/op_store.h"

static void split(char* p, char** v, int max)
{
    int n = 0;
    char* end = p + BREG_REG_BYTES;

    while (p < end && *p && n < max - 1) {
        v[n++] = p;

        while (p < end && *p) {
            p++;
        }
        p++;
    }

    v[n] = NULL;
}

static int spawn_init(struct subprocess_info* info, struct cred* new)
{
    __u64* pid_out = info->data;

    WRITE_ONCE(*pid_out, (__u64) task_pid_nr(current));
    return 0;
}

static void spawn_cleanup(struct subprocess_info* info)
{
    kfree(info->argv);
    kfree(info->envp);
}

void op_spawn(struct labrctl_ctl* ctl, __u64* bufferpage)
{
    (void) ctl;

    char* base = (char*) bufferpage;
    char** argv = kcalloc(MAX_ARGV, sizeof(*argv), GFP_KERNEL);
    char** envp = kcalloc(MAX_ENVP, sizeof(*envp), GFP_KERNEL);

    if ((argv == NULL) || (envp == NULL)) {
        kfree(argv);
        kfree(envp);
        WRITE_ONCE(((__u64*) base)[0], 0);
        return;
    }

    base[2 * BREG_REG_BYTES - 1] = 0;
    base[3 * BREG_REG_BYTES - 1] = 0;

    split(base + BREG_REG_BYTES, argv, MAX_ARGV);
    split(base + 2 * BREG_REG_BYTES, envp, MAX_ENVP);
    struct subprocess_info* sub_info = call_usermodehelper_setup(
        argv[0],
        argv,
        envp,
        GFP_KERNEL,
        spawn_init,
        spawn_cleanup,
        base
    );

    if (sub_info == NULL) {
        kfree(argv);
        kfree(envp);
        WRITE_ONCE(((__u64*) base)[0], 0);

        pr_err("Could not set up usermode binary!\n");
        return;
    }

    int ret = call_usermodehelper_exec(sub_info, UMH_WAIT_EXEC);
    if (ret) {
        WRITE_ONCE(((__u64*) base)[0], 0);

        pr_err("Could not execute %s: %d\n", base + BREG_REG_BYTES, ret);
        return;
    }
}
