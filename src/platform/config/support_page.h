/* The in-game Config's SUPPORT page: save a crash report, check for a newer release (docs/platform/diagnostics.md). */
#ifndef P4PC_CONFIG_SUPPORT_PAGE_H
#define P4PC_CONFIG_SUPPORT_PAGE_H

/* Opens a folder (is_folder 1, a path) or an address (0) for the player: the file manager or the browser. 0, or -1. A test supplies its own. */
typedef int (*P4SupportOpener)(const char *what, int is_folder, void *user);

typedef struct P4SupportConfig {
    const char *dir;     /* the profile folder: p4pc.ini, the logs and crash-reports/ */
    const char *version; /* this build's release ("v0.1.5"), or NULL */
    P4SupportOpener opener;
    void *opener_user;
} P4SupportConfig;

/* A desktop player run (no test switch): starts the update check when it is due and registers the SUPPORT page and its root row. Does nothing for a gate, a
 * test, or Android (its launcher has both). Call once, after the log is rotated. */
void p4support_init(void);

/* The part the unit test calls: registers the page and the row for `config`. 0, or -1. */
int p4support_register(const P4SupportConfig *config);
void p4support_unregister_for_test(void);

#endif
