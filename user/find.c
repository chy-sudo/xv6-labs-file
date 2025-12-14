// 保留内核头文件引用，手动定义所有必要宏
#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/param.h"
#include "user/user.h"

#define NULL ((void*)0)
#define PATH_MAX 128    // 最大路径长度
#define O_RDONLY 0      // 只读打开标识

// 全局存储匹配条件
char *target_name = NULL;
char target_type = '\0';
int target_inode = -1;
int target_nlink = -1;

int statx(const char *path, int follow, struct stat *st);

// 参数解析函数
void parse_args(int argc, char *argv[]) {
  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "-name") == 0 && i+1 < argc) {
      target_name = argv[++i];
    } else if (strcmp(argv[i], "-type") == 0 && i+1 < argc) {
      char t = argv[++i][0];
      if (t == 'f' || t == 'd' || t == 's' || t == 'o') {
        target_type = t;
      } else {
        // 错误信息：无效的类型参数
        printf("find: invalid type - %c (only f/d/s/o allowed)\n", t);
        exit(1);
      }
    } else if (strcmp(argv[i], "-inode") == 0 && i+1 < argc) {
      target_inode = atoi(argv[++i]);
      if (target_inode < 0) {
        printf("find: inode must be non-negative\n");
        exit(1);
      }
    } else if (strcmp(argv[i], "-nlink") == 0 && i+1 < argc) {
      target_nlink = atoi(argv[++i]);
      if (target_nlink < 0) {
        printf("find: nlink must be non-negative\n");
        exit(1);
      }
    } else {
      // 错误信息：参数格式错误，输出用法
      printf("usage: find [-name filename] [-type f/d/s/o] [-inode num] [-nlink num]\n");
      exit(1);
    }
  }
}

// 条件匹配函数
int match(struct stat *st, char *filename) {
  // 1. 文件名匹配
  if (target_name != NULL && strcmp(filename, target_name) != 0) {
    return 0;
  }

  // 2. 文件类型匹配
  if (target_type != '\0') {
    int type_match = 0;
    switch (target_type) {
      case 'f': type_match = (st->type == T_FILE); break;
      case 'd': type_match = (st->type == T_DIR); break;
      case 's': type_match = (st->type == T_SLINK); break;
      case 'o': type_match = (st->type != T_FILE && st->type != T_DIR && st->type != T_SLINK); break;
    }
    if (!type_match) return 0;
  }

  // 3. inode 编号匹配
  if (target_inode != -1 && st->ino != target_inode) {
    return 0;
  }

  // 4. 硬链接数匹配
  if (target_nlink != -1 && st->nlink != target_nlink) {
    return 0;
  }

  return 1;
}

// 路径拼接函数：
void path_join(char *full_path, char *curr_dir, char *filename) {
  int i = 0;

  // 1. 复制当前目录路径到 full_path
  while (curr_dir[i] != '\0' && i < PATH_MAX - 1) {
    full_path[i] = curr_dir[i];
    i++;
  }

  // 2. 如果当前目录不是根目录，且未达路径长度上限，拼接 "/"
  if (i > 0 && full_path[i-1] != '/' && i < PATH_MAX - 1) {
    full_path[i] = '/';
    i++;
  }

  // 3. 拼接文件名/子目录名
  int j = 0;
  while (filename[j] != '\0' && i < PATH_MAX - 1) {
    full_path[i] = filename[j];
    i++;
    j++;
  }

  // 4. 添加字符串结束符（关键）
  full_path[i] = '\0';
}

// 递归遍历函数
void traverse(char *curr_dir) {
  int fd;
  struct dirent de;
  struct stat st;
  char full_path[PATH_MAX];

  // 打开当前目录
  if ((fd = open(curr_dir, O_RDONLY)) < 0) {
    printf("find: cannot open %s\n", curr_dir);
    return;
  }

  // 检查当前目录是否有效（调用statx系统调用）
  if (statx(curr_dir, 0, &st) < 0 || st.type != T_DIR) {
    printf("find: %s is not a directory\n", curr_dir);
    close(fd);
    return;
  }

  // 遍历目录下所有条目
  while (read(fd, &de, sizeof(de)) == sizeof(de)) {
    // 跳过无效条目、当前目录（.）、父目录（..）
    if (de.inum == 0 || strcmp(de.name, ".") == 0 || strcmp(de.name, "..") == 0) {
      continue;
    }

    // 手动拼接路径
    path_join(full_path, curr_dir, de.name);

    // 获取文件状态
    if (statx(full_path, 0, &st) < 0) {
      printf("find: cannot stat %s\n", full_path);
      continue;
    }

    // 满足条件则输出
    if (match(&st, de.name)) {
      printf("%s\n", full_path);
    }

    // 递归遍历子目录
    if (st.type == T_DIR) {
      traverse(full_path);
    }
  }

  close(fd);
}

// main 函数
int main(int argc, char *argv[]) {
  parse_args(argc, argv);
  traverse(".");  // 从当前目录开始递归遍历
  exit(0);
}
