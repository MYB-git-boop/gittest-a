#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include "bmp.h"
#include <stdlib.h>
#include "lcd.h"

int fd_bmp = -1 ; //保存图片的像素点信息
int laizi = 0 ;

/*
    打开一张图片，并判断他是否为BMP格式
*/
bool Bmp_Init(const char* pathname)
{
    //1.打开图片
    fd_bmp = open(pathname,O_RDONLY);
    if(fd_bmp == -1)
    {
        perror("open bmp:");
        return false ;
    }
    //2.从文件的开头读取两个字节，判断图片的格式
    char buf[2] = {0} ;
    read(fd_bmp , buf , 2);
    if(buf[0] == 0x42 && buf[1] == 0x4D)
    {
        return true ;
    }
    close(fd_bmp);
    return false ;

}

/*
    读取BMP图片的像素点信息
*/
char* Read_Bmp(int* w , int* h , short* d)
{
    //1.读取出宽度、高度、色深的数据
    //偏移光标位置，读取图片的宽度、高度、色深
    lseek(fd_bmp,0x12,SEEK_SET); //先读取宽度数据
    read(fd_bmp , w , 4) ;
    //高度数据存放地址就在宽度后面，所以可以直接读取
    read(fd_bmp,h,4);

    //偏移光标位置到色深数据，读取两个字节
    lseek(fd_bmp,0x1C,SEEK_SET);
    read(fd_bmp,d,2);
    printf("w = %d , h = %d , d = %d\n",*w,*h,*d);

    //2.计算出图片的像素数组的实际大小
    int line_size = abs(*w)*(*d/8) ;
    laizi = 0 ; //保存每一行的填充物的大小
    if(line_size % 4)
    {
        laizi = 4 - line_size % 4 ;
    }
    int line_real_size = line_size + laizi ; //保存一行实际的大小

    //像素数组大小为： 一行实际的大小*高度
    int bmp_size = line_real_size*abs(*h);
    printf("bmp_size = %d\n",bmp_size);

    //3.偏移光标位置到像素数组地址，从图片中将所有的像素点信息全部读取出来
    lseek(fd_bmp,54,SEEK_SET);
    char* p = (char*)malloc(bmp_size);
    read(fd_bmp , p , bmp_size);

    return p ;
}


/*
    将读取出来的像素点信息写入到LCD文件中
    以(x,y)为起点，显示指定的像素点信息
*/
void Write_Bmp(char* p ,int w ,int h ,short d,int x , int y)
{
    int color ; //保存每一个像素点重新组合的颜色
    unsigned char a,r,g,b;
    int index = 0 ; //保存下标偏移
    //1.通过色深来判断，分别将图片的每一个像素点重新组合成(ARGB)的形式
    for(int i = 0 ; i < abs(h); i++) //遍历每一行
    {
        for(int j = 0 ; j < abs(w); j++) //遍历每一列
        {
            b = p[index++];
            g = p[index++];
            r = p[index++];
            if(d == 24)
            {
                a = 0 ;
            }
            else if(d == 32)
            {
                a = p[index++];
            }
            //将读取出来的基色重新组合成一个颜色
            color = a << 24 | r << 16 | g << 8 | b ;

             //2.将每一个重新组合出来的像素点写入到LCD文件中
             //判断文件的高度和宽度的影响
            Draw_Point( w > 0 ? j + x: abs(w) - 1 - j + x ,
                        h > 0 ? h -1 - i + y: i +y, color);
        }
        //每一行结束，需要跳过后面的填充物
        index += laizi ;
    }
}

/*
    释放图片
*/
void Bmp_Free(char* p)
{
    close(fd_bmp);
    free(p);
}


/*
    以(x,y)为起点，显示路径名为 pathname的BMP图片
*/
void Show_Bmp(const char* pathname , int x , int y)
{
   
    if(Bmp_Init(pathname))
    {
        int w , h ;
        short d ;
        char* p = Read_Bmp(&w,&h,&d);
        Write_Bmp(p,w,h,d,x,y);
        Bmp_Free(p);
    }
}

/*
    显示图片的部分区域
    src_x, src_y: 源图片中的起始坐标
    width, height: 要显示的区域大小
    dest_x, dest_y: 在屏幕上的目标位置
*/
void Show_Partial_Bmp(const char *bmp_path, int src_x, int src_y, int width, int height, int dest_x, int dest_y) {
    // 1. 打开图片文件
    int fd = open(bmp_path, O_RDONLY);
    if (fd == -1) {
        perror("open bmp");
        return;
    }
    
    // 2. 读取图片头信息
    int w, h;
    short d;
    lseek(fd, 0x12, SEEK_SET);
    read(fd, &w, 4);
    read(fd, &h, 4);
    lseek(fd, 0x1C, SEEK_SET);
    read(fd, &d, 2);
    
    // 3. 计算一行像素的实际大小（包括填充）
    int line_size = abs(w) * (d / 8);
    int padding = 0;
    if (line_size % 4) {
        padding = 4 - line_size % 4;
    }
    int line_real_size = line_size + padding;
    
    // 4. 定位到像素数据的起始位置
    lseek(fd, 54, SEEK_SET);
    
    // 5. 读取指定区域的像素数据
    // 注意：BMP文件是从下往上存储的，所以我们需要从底部开始读取
    for (int y = 0; y < height; y++) {
        // 计算源文件中的行位置（从底部开始）
        int src_line = abs(h) - 1 - (src_y + y);
        lseek(fd, 54 + src_line * line_real_size + src_x * (d / 8), SEEK_SET);
        
        // 读取一行像素
        char *line_buf = malloc(line_size);
        read(fd, line_buf, line_size);
        
        // 6. 将像素数据写入LCD
        for (int x = 0; x < width; x++) {
            int offset = x * (d / 8);
            unsigned char b = line_buf[offset];
            unsigned char g = line_buf[offset + 1];
            unsigned char r = line_buf[offset + 2];
            unsigned char a = (d == 32) ? line_buf[offset + 3] : 0;
            
            int color = (a << 24) | (r << 16) | (g << 8) | b;
            Draw_Point(dest_x + x, dest_y + y, color);
        }
        
        free(line_buf);
    }
    
    close(fd);
}