#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if(argc == 4 && argv[1][0] == '-' && argv[1][1] == 's' && argv[1][2] == '\0') {
    if (softlink(argv[2], argv[3]) < 0) {
      fprintf(2, "softlink %s %s:failed\n", argv[2], argv[3]);
    }
    exit(0);
  } else if (argc == 3) {
    if (link(argv[1], argv[2]) < 0) {
      fprintf(2, "link %s %s: failed\n", argv[1], argv[2]);
    }
    exit(0);
  } else {
    exit(1);
  }
}
