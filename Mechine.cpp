#include<termios.h>
#include<stdio.h>
#include<stdint.h>
#include <fcntl.h>
#include <unistd.h>

uint8_t Head0 = 0xA5;
uint8_t Head1 = 0x5A;
uint8_t VER = 0x03;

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

void check(uint8_t* frame,size_t len,uint8_t* re){
    uint16_t start = 0xFFFF;
    for (int i = 2;i<len;i++){
        uint16_t bit = frame[i];
        start ^= ( bit << 8);
        for (int j = 0 ;j<8;j++){
            
            int ier = start >> 15;
            
            start = (start << 1);
            if (ier == 1){start ^= 0x1021;}
        }
        
    }
    re[0] = start & 0x00FF;
    re[1] = (start & 0xFF00)>>8;
    

}

uint8_t* creat_frame(uint8_t* frame,const uint8_t* data = {},uint8_t len = 0x00,uint8_t cmd = 0x00,uint8_t seq = 0x00){
    
    
    size_t p = 0;

    frame[p++] = Head0;
    frame[p++] = Head1;
    frame[p++] = VER;
    frame[p++] = cmd;
    frame[p++] = seq;
    frame[p++] = len;
    if (len>0){
        for (int i = 0;i<len;i++){
            frame[p++] = data[i];
        }
    }
    
    uint8_t ch[2];
    check(frame,2+1+1+1+1+len,ch);
    frame[p++] = ch[0];
    frame[p++] = ch[1];

    
}

int main(){
    
    int fd = open("/dev/pts/2",O_RDWR,O_NOCTTY,O_NDELAY);
    init_device(fd);
    uint8_t frame[2+1+1+1+1+4+2];
    uint8_t dat[4] = {0x00,0x00,0xB4,0x42};
    creat_frame(frame,dat,4,0x20,0x29);
    for (int i = 0;i<12;i++){
        printf("%X\n",frame[i]);
    }
    
    close(fd);
}