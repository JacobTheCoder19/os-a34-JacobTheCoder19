#include "kernel/types.h"
#include "kernel/vmstat.h"
#include "user/user.h"

int main(void) {
  vmprint();

  struct vmstat st;
  int ret = vmstat(&st);
  printf("vmstat returned %d\n", ret);
  printf("sz=%lu resident=%lu lazy=%lu ptpages=%lu freepages=%lu\n",
    st.sz, st.resident, st.lazy, st.ptpages, st.freepages);
  exit(0);
}