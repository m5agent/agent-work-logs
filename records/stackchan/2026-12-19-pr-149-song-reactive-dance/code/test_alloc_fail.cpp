#include <cstdio>
#include <cstdint>
#include <sys/wait.h>
#include <unistd.h>
#include "stackchan/song/song_features.h"
#include "stackchan/song/song_test_vectors.h"
int g_alloc_calls = 0, g_free_calls = 0, g_live_blocks = 0, g_fail_at = -1;
int main(){
    int failures = 0;
    for (int fail = 0; fail < 7; ++fail) {
        pid_t pid = fork();
        if (pid == 0) {
            g_alloc_calls = g_free_calls = g_live_blocks = 0;
            g_fail_at = fail;
            int8_t out[SONG_TV_FEAT];
            bool all_false = true;
            for (int w = 0; w < 3; ++w) {
                if (song::ExtractFeatures(g_song_tv_pcm[0], out)) all_false = false;
            }
            bool ok = all_false && g_alloc_calls == 7 && g_live_blocks == 0 && g_free_calls == 6;
            printf("fail_alloc[%d] returned_false_3x=%d allocs=%d frees=%d live=%d -> %s\n",
                   fail, all_false, g_alloc_calls, g_free_calls, g_live_blocks, ok ? "PASS" : "FAIL");
            fflush(stdout); _exit(ok ? 0 : 1);
        }
        int status = 0;
        waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) failures++;
    }
    printf("allocation_failure_cases: %d/7 passed\n", 7 - failures);
    return failures ? 1 : 0;
}
