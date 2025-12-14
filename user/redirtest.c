#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fcntl.h"

// 命令列表
const char *cmds[] = {
    // 测试覆盖写（>）
    "echo First: Overwrite test > test_redir.txt",
    // 查看覆盖写结果
    "cat test_redir.txt",
    // 测试追加写（>>）
    "echo Second: Append test >> test_redir.txt",
    // 查看追加写结果
    "cat test_redir.txt",
    // 追加 (>>)
    "echo Third: More append >> test_redir.txt",
    "cat test_redir.txt",
    // 覆盖写>
    "echo Forth: Overwrite test > test_redir.txt",
    // 清理测试文件
    "rm test_redir.txt"
};

// 命令列表的长度（数组元素个数）
#define CMD_COUNT (int)(sizeof(cmds) / sizeof(cmds[0]))

// 错误处理函数
void error(const char *msg, const char *arg) {
    fprintf(2, "ERROR: %s %s\n", msg, arg ? arg : "");
    exit(1);
}

int main(int argc, char *argv[]) {
    int pid;
    int status;

    printf("=== Auto execute commands start ===\n");

    // 执行命令列表中的每条命令
    for (int i = 0; i < CMD_COUNT; i++) {
        const char *cmd = cmds[i];
        printf("\n[Command %d/%d] Executing: %s\n", i+1, CMD_COUNT, cmd);

        // 3. fork 子进程，用于执行当前命令
        if ((pid = fork()) < 0) {
            error("fork failed for command", cmd);
        }

        if (pid == 0) {
            // 4. 子进程：调用 shell 执行命令（sh -c "cmd"）
            // argv 格式：["sh", "-c", "具体命令", NULL]
            char *sh_argv[] = {"sh", "-c", (char*)cmd, 0};
            exec("sh", sh_argv);  // 执行 shell，传入命令参数

            // 如果 exec 返回，说明执行失败（如命令不存在）
            error("exec sh failed for command", cmd);
            exit(1);
        } else {
            // 5. 父进程：等待子进程执行完成（确保命令按顺序执行）
            int child_pid = wait(&status);
            if (child_pid < 0) {
                error("wait failed for command", cmd);
            }
            // 提取退出状态：xv6 中退出状态存放在 status 的高 8 位
            int exit_status = (status >> 8) & 0xFF;
            if (exit_status != 0) {
                fprintf(2, "WARNING: Command failed (exit status %d): %s\n", exit_status, cmd);
            } else {
                printf("Command succeeded: %s\n", cmd);
            }
        }
    }

    printf("\n=== All commands executed ===\n");
    exit(0);
}
