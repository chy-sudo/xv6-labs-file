#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/param.h"

int statx(const char *path, int follow, struct stat *st);

// 辅助函数：文件类型转字符串
static char* file_type(short type) {
  switch(type) {
    case T_FILE:   return "regular file";
    case T_DIR:    return "directory";
    case T_SLINK:  return "symbolic link";  
    case T_DEVICE: return "device file";
    default:       return "unknown type";
  }
}

// 辅助函数：解析命令行参数
static int parse_args(int argc, char *argv[], char **path) {
  int follow = 1;  // 默认跟随软链接
  *path = 0;

  if (argc == 2) {
    *path = argv[1];
  } else if (argc == 3 && strcmp(argv[1], "-L") == 0) {
    follow = 0;  
    *path = argv[2];
  } else {
    exit(1);
  }

  if (*path == 0 || strlen(*path) == 0) {
    exit(1);
  }
  return follow;
}


int main(int argc, char *argv[]) {
  char *path;
  int follow = parse_args(argc, argv, &path);
  struct stat st;

  statx((const char *)path, follow, (struct stat *)&st);

  // 格式化输出最终结果
  printf("File: %s\n", path);
  printf("Type: %s\n", file_type(st.type));  
  printf("Inode: %d\n", st.ino);
  printf("Size: %ld bytes\n", st.size);
  printf("Hard Links: %d\n", st.nlink);
  printf("Device: %d\n", st.dev);

  exit(0);
}
