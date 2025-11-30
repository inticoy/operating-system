#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int main(int argc, char *argv[])
{
	char *buf = "My student ID is 2019031776";
	int pid;
	int ppid;

	pid = getpid();
	ppid = getppid();
	printf("%s\n", buf);
	printf("My pid is %d\n", pid);
	printf("My ppid is %d\n", ppid);
	exit(0);
}