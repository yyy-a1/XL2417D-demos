#include    "platform.h"
#include    <math.h>



extern void gpadc_config_channel(uint16_t channel);
extern int  get_gpadc_val(uint8_t);
extern void xc_timer_init(uint8_t timer_num,uint32_t us);

/* ---------------------------------------------------------------------------------------------------
- 函数名称: xc_gpadc
- 函数功能: 
- 输入参数: 无
- 返 回 值:
- 创建日期: 2019-05-23
----------------------------------------------------------------------------------------------------*/
void xc_gpadc(void)
{
	    xc_timer_init(3,20000);//200ms	
		//单路ADC使用
		Init_adc();//adc初始化
		///adc_gpio_config(4);//adc管脚配置
        ///adc_gpio_config(5);//adc管脚配置
        adc_gpio_config(6);//adc管脚配置
        ///adc_gpio_config(7);//adc管脚配置
        gpio_mux_ctl(2,0);
		gpio_fun_sel(2,0);
	    gpio_fun_inter(2,0); 
		gpio_direction_output(2);
	    gpio_output_low(2);
	
		gpadc_config_channel(6);//通道选择 [通道0:0] [通道1:1] [通道2:2] [通道3:3] [通道4:4] [通道5:5] [通道6:6] [通道7:7] [通道8:8]  
        while(1);
}
/* ---------------------------------------------------------------------------------------------------
- 函数名称: xc_gpadc_handle
- 函数功能: ---将其放入定时器里每隔一段时间函数执行一次
- 输入参数: 无
- 返 回 值:
- 创建日期: 2019-05-23
----------------------------------------------------------------------------------------------------*/
void xc_gpadc_handle(void)
{
		
		#if 0 //测试单路ADC
		char count=5;
		while(count--)
		{   
			
			int t=get_gpadc_val(4);
			if(t<0) 
			{
				continue;
			}
			else    
			{
				printf("Voltage:%f V\n",((t+1)*2.4)/(1.0*1024));//
				break;
			}
		}
		#endif
		
		#if 1 //测试多路ADC手动切换---前两次采集的模拟量会由于没有到达稳定时间的原因 采集失真
		static char state=6;
		char count=5;
		while(count--)
		{   
			
			int t=get_gpadc_val(state);
			if(t<0) 
			{
				continue;
			}
			else    
			{
				printf("channel:%d======Voltage:%f V\r\n",state,((t+1)*2.4)/(1.0*1024));
				/*switch(state)//轮流切换采集四个通道的电压值
				{
                    
					case 4:gpadc_config_channel(5);state=5;break;
					case 5:gpadc_config_channel(6);state=6;break;
					case 6:gpadc_config_channel(7);state=7;break;
					case 7:gpadc_config_channel(4);state=4;break;
					default:break;
				}*/
                __write_hw_reg32(GPADC_FIFO_CTL , 0x10);//对 FIFO 进 行 一 次 清 空 操 作
                __write_hw_reg32(GPADC_FIFO_CTL , 0x00);////注意读一次后一定要清空FIFO否则会引起严重的滞后效应
                break;
			}
		}
		gpio_mux_ctl(2,0);
		gpio_fun_sel(2,0);
	    gpio_fun_inter(2,0); 
		gpio_direction_output(2);
	    gpio_output_low(2);
		
		#endif

}

/*
通用ADC接收模块 位宽32bits 从高到低{高16位[2bits NA]+[4bits 通道号]+[10bits 数据]}+{低十六位[2bits NA]+[4bits 通道号]+[10bits 数据]}
*/

/* ---------------------------------------------------------------------------------------------------
- 函数名称: get_gpadc_val
- 函数功能: 获取adc通道值
- 输入参数: 要获取的通道号
- 返 回 值：返回adc采样的值 获取失败返回负值
- 创建日期: 2019-05-23
- 注    意：通道8 --测量内部VDD电压(3.3*(2/3)=2.2V --测量外部满量程为1023 2.4v        
----------------------------------------------------------------------------------------------------*/
int get_gpadc_val(uint8_t ch)
{
	uint32_t val;
    int t=0;
    uint8_t count=5;
    while(count--)
    {
        __read_hw_reg32(GPADC_FIFO,val);
        if((((val>>26)&0xF)==ch) && (ch==((val>>10)&0xF))){
            if(abs(((val>>16)&0x03FF)-(val&0x3FF))>25){t=-2;}//25*(2.4/1024)=0.058V
            else{t=((uint32_t)(val&0x3FF)+(uint32_t)(((val>>16)&0x03FF)))/2;break;}   
        }
        else{t=-1;}	 
    }
    __write_hw_reg32(GPADC_FIFO_CTL , 0x10);//对 FIFO 进 行 一 次 清 空 操 作
	__write_hw_reg32(GPADC_FIFO_CTL , 0x00);////注意读一次后一定要清空FIFO否则会引起严重的滞后效应
    return t;
}
/* ---------------------------------------------------------------------------------------------------
- 函数名称: gpadc_config_channel
- 函数功能: adc通道配置
- 输入参数: 通道ID
- 创建日期: 2019-05-23
----------------------------------------------------------------------------------------------------*/
void gpadc_config_channel(uint16_t channel)
{		
	__write_hw_reg32(GPADC_CHAN_CTL ,channel);
}
