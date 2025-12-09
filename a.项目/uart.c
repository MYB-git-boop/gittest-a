#include <termios.h> // 串口结构体的头文件
#include "uart.h"

/*
    串口初始化函数：
        @filename : 你想要配置的串口路径名
        @baudrate : 你想要配置的波特率,目前支持9600 115200 38400
*/
int Uart_Init(const char* filename , int baudrate)
{
    //1.打开串口 : 读写打开
    int fd = open(filename , O_RDWR);
    if(fd == -1)
    {
        printf("open uart error\n");
        return -1 ;
    }

    //2.配置串口结构体信息
    struct termios myserial ; //保存串口配置信息
    //2.1清空结构体:将所有的都初始化为0
    memset(&myserial, 0 , sizeof(myserial));
    myserial.c_cflag |= (CLOCAL | CREAD);
    //2.2设置控制模式状态，本地连接，接受使能
	//设置 数据位
	myserial.c_cflag &= ~CSIZE;   //清空数据位
	myserial.c_cflag &= ~CRTSCTS; //无硬件流控制
	myserial.c_cflag |= CS8;      //数据位:8

	myserial.c_cflag &= ~CSTOPB;//   //1位停止位
	myserial.c_cflag &= ~PARENB;  //不要校验

    //2.3设置波特率：
    switch(baudrate)
    {
        case 9600:
            cfsetospeed(&myserial, B9600);  //设置波特率,B9600是定义的宏
	        cfsetispeed(&myserial, B9600);
            break ;
        case 115200 :
            cfsetospeed(&myserial, B115200);  //设置波特率,B115200是定义的宏
            cfsetispeed(&myserial, B115200);
        case 38400:
            cfsetospeed(&myserial, B38400);  //设置波特率,B38400是定义的宏
	        cfsetispeed(&myserial, B38400);
    }

    /* 刷新输出队列,清除正接受的数据 */
	tcflush(fd, TCIFLUSH);
	/* 改变配置 */
	tcsetattr(fd, TCSANOW, &myserial);
	return   fd;
}


/*
    US-100获取测距
        @filename : 需要打开的串口文件
*/
void US_100(const char* filename)
{
    //1.初始化串口
    int fd = Uart_Init(filename, 9600);
    if(fd == -1)
    {
        printf("open uart error\n");
        return ;
    }

    //2.按照通信协议来收发数据
    char cmd = 0x55 ; //开发板需要先发送给US-100的命令
    while(1)
    {
        //1.发送控制命令
        write(fd,&cmd,1);
        //延时等待响应
        sleep(1);
        unsigned char buf[2] = {0} ; //保存US-100发送过来的数据
        read(fd,buf,2);
        int L = buf[0] << 8 | buf[1] ; //数据处理
        L /= 10 ; //单位转换成厘米
        printf("测得的距离为： %d\n",L);
    }
}


/*
    GY-39获取光照强度数据：
         @filename : 需要打开的串口文件
*/
void GY39_Get_GZ(const char* filename)
{
    int GZ = 0 ; //保存光照强度值
    //1.初始化串口
    int fd = Uart_Init(filename, 9600);
    if(fd == -1)
    {
        printf("open uart error\n");
        return ;
    }

    //2.开发板给GY-39发送控制指令
    unsigned char send_buf[3] = {0xa5,0x81,0x26};
    unsigned char rev_buf[9] = {0} ; //保存获取到的光照强度数据
    write(fd,send_buf,3);
    sleep(1); //等待传感器完成配置

    //3.去一直获取数据，处理数据
    while(1)
    {
        int ret = read(fd ,rev_buf,9 );
        if(ret != 9)
        {
            continue ; //直接舍弃这组数据，重新读下一组
        }
        if(rev_buf[2] == 0x15) //表示该帧数据类型为光照强度
        {
            GZ = rev_buf[4] << 24 | rev_buf[5] << 16 | rev_buf[6] << 8 | rev_buf[7] ;
            GZ /= 100 ;
            printf("GZ = %d\n",GZ);
        }
    }
}


/*
GY39温度传感
*/
void GY_39_qita(const char* filename)
{
    //1.初始化串口
    int fd = Uart_Init(filename, 9600);
    if(fd == -1)
    {
        printf("open uart error\n");
        return ;
    }

    //2.按照通信协议来收发数据
     unsigned char cmd[3] = {0xA5, 0x82, 0x27}; // 
      //1.发送控制命令
    write(fd,&cmd,3);
    while (1)
    {
        //延时等待响应
        sleep(1);
        unsigned char buf[15] = {0} ; //保存GY-39发送过来的数据
       int n  = read(fd, buf, 15);
        if(n != 15) {
            printf("读取数据失败，实际读取字节数: %d\n", n);
            continue;
        }
        else
        {
        if(buf[2] == 0x45)
        {
            // 温度
            short raw_temp = (buf[4] << 8) | buf[5];
            float temperature = raw_temp / 100.0f;

            // 气压
            unsigned int raw_qiya = (buf[6] << 24) | (buf[7] << 16) | (buf[8] << 8) | buf[9];
            float qiya = raw_qiya / 100.0f;

            // 湿度
            unsigned short raw_shidu = (buf[10] << 8) | buf[11];
            float shidu = raw_shidu / 100.0f;

            // 海拔
            short raw_haiba = (buf[12] << 8) | buf[13];
            float haiba = raw_haiba / 100.0f;

            printf("测得的温度为： %.2f°C\n", temperature);
            printf("测得的气压为： %.2f hPa\n", qiya);
            printf("测得的湿度为： %.2f%%\n", shidu);
            printf("测得的海拔为： %.2f m\n", haiba);
        }
        
        }   
    }
}

