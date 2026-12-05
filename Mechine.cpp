#include<termios.h>
#include<stdio.h>
#include<stdint.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>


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
    Ter.c_cc[VTIME] = 50;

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

void creat_frame(uint8_t* frame,const void* data,int len = 0,uint8_t cmd = 0x00,uint8_t seq = 0x00){
    
    
    size_t p = 0;

    frame[p++] = Head0;
    frame[p++] = Head1;
    frame[p++] = VER;
    frame[p++] = cmd;
    frame[p++] = seq;
    
    if (data != nullptr){
        frame[p++] = len;
        memcpy(frame+p,data,len);
        p+= len;
    }
    else{
        frame[p++] = 0x00;
    }
    uint8_t ch[2];
    check(frame,2+1+1+1+1+(data==nullptr?0:len),ch);
    frame[p++] = ch[0];
    frame[p++] = ch[1];

    
}

void sendFrame(int fd,uint8_t* frame,int len){
    ssize_t written = 0;
    
    while (written<len)
    {
        
        written += write(fd,frame+written,len-written);
    }
}


int main(){
    
    int fd = open("/dev/pts/0",O_RDWR,O_NOCTTY,O_NDELAY);
    uint8_t seq = 0x00;
    init_device(fd);
    
    while (1){
        
        
        int cmd = 0;
        scanf("%d",&cmd);
        
        if (cmd == 0x00){break;}
        if (cmd == 0x01){
            printf(">> 01\n");
            uint8_t frame[8];
            creat_frame(frame,nullptr,0,0x01,seq++);
            sendFrame(fd,frame,8);
        }
        else if (cmd == 0x02){
            printf(">> 02\n");
            uint8_t frame[8];
            creat_frame(frame,nullptr,0,0x02,seq++);
            sendFrame(fd,frame,8);
        }
        else if (cmd == 0x03)
        {
            printf(">> 02\n");
            uint8_t frame[8];
            creat_frame(frame,nullptr,0,0x03,seq++);
            sendFrame(fd,frame,8);
        }
        else if (cmd == 0x20)
        {
            printf(">> 20\n");
            _Float32 jiaodu;
            scanf("%f",&jiaodu); 
            uint8_t frame[12];
            creat_frame(frame,&jiaodu,4,0x20,seq++);
            sendFrame(fd,frame,12);
        }
        else if (cmd == 0x30)
        {
            printf(">> 30 >> 进入底片模式\n"); 
            printf("N=");
            uint8_t n = 0;
            scanf("%d",&n);
            uint8_t input[1+9*n];
            memcpy(input,&n,1);
            for (uint16_t i=0;i<n;i++){
                uint16_t id = i+1;
                printf("\n样本:%d",id);
                memcpy(input+1+9*i,&id,2);
                uint8_t tongdao;
                printf("\n通道号:");
                scanf("%d",&tongdao);
                memcpy(input+3+9*i,&tongdao,1);
                _Float32 cejiao ;
                printf("\n实测角:");
                scanf("%f",&cejiao);
                memcpy(input+4+9*i,&cejiao,4);
                uint16_t light;
                printf("\n实测光强:");
                scanf("%d",&light);
                memcpy(input+8+9*i,&light,2);
            }
            uint8_t frame[8+1+9*n];
            creat_frame(frame,input,1+9*n,0x30,seq++);
            sendFrame(fd,frame,8+1+9*n);
        }
        else if (cmd == 0x40)
        {
            printf(">> 02\n");
            uint8_t frame[8];
            creat_frame(frame,nullptr,0,0x40,seq++);
            sendFrame(fd,frame,8);
        }
        else{printf("sth wrong\n");}
        uint8_t get[1024];
        int mark = -1;
        read(fd,get,sizeof(get));
        for (int i = 0; i< 1024;i++){
            if (get[i]==Head0){mark = i;}
        }
        for (int i = 0; i< 1024;i++){
            if ((get[i] == Head1 ) && (i == mark+1) && (get[mark+4] == seq-1)){
                for (int j = 0;j<8+get[mark+5];j++){
                    printf("%0.2X",get[j]);
                }
            }
        }
        printf("\n");
    }
    
    close(fd);
}