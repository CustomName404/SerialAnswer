#include<termios.h>
#include<stdio.h>
#include<string.h>
#include <fcntl.h>
#include <unistd.h>

void init_device(int fd,speed_t botelv = B115200){
    
    struct termios Ter;
    tcgetattr(fd,&Ter);

    cfmakeraw(&Ter);

    cfsetispeed(&Ter,botelv);
    cfsetospeed(&Ter,botelv);

    Ter.c_cflag &= ~PARENB;
    Ter.c_cflag &= ~CSTOPB;
    Ter.c_cflag &= ~CSIZE;
    Ter.c_cflag |= CS8;
    Ter.c_cflag &= ~CRTSCTS;
    Ter.c_cflag |= CREAD | CLOCAL;

    Ter.c_cc[VMIN] = 0;
    Ter.c_cc[VTIME] = 10;

    tcsetattr(fd,TCSANOW,&Ter);
}


int main(){
    int fd = open("/dev/pts/2",O_RDWR,O_NOCTTY,O_NDELAY);
    init_device(fd);

    const int msg[2] = {0,1};
    write(fd,msg,2);

    char reply[256];
    int n = read(fd,reply,sizeof(reply));
    if (n>0){
        printf("%s",n);
        scanf("%d",n);
    }
    
    close(fd);
}