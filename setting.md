telnet -l /bin/sh
export TSLIB_TSDEVICE=/dev/input/event1 


摄像头节点: /dev/video1
采集格式: YUYV
采集尺寸: 800x600
帧率: 15fps
LVGL 显示格式: RGB888
显示位置: x=112, y=0
拍照格式: BMP 800x600
图片居中显示


在 custom.c 里调用：
#include "camera_app.h"

void custom_init(lv_ui *ui)
{
    camera_app_init(ui);
}


 screen_browse下的cont_browse下的btn_1改名为btn_brow_to_shot，在这个界面增加btn_delete 用来删除照片，点击拍摄以后屏幕上出现label_save_ok，持续50ms就消失


 echo -e "\033[9;0]" > /dev/tty0


cat /sys/module/kernel/parameters/consoleblank

printf '\033[9;0]' > /dev/tty0

printf '\033[13]' > /dev/tty0