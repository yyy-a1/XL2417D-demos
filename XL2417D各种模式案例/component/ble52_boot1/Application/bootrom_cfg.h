#ifndef     __BOOT_CFG
#define     __BOOT_CFG


#define     FIRMWARE_CODE_ADDR      0x10000000
#define     BOOT_INDEX_NUM          2
#define		BOOT_DATA_LENGTH		3
#define     BOOT_HEAD_FLAG        	0x55

#define     MONITOR_BUFF_TYPE		2
#define     MONITOR_BUFF_LEN        100

#define     PACKET_FULL_LEN         256
#define     PACKET_INFO_LEN         4


typedef     struct
{
    uint8_t reserved_dummy[4];
    uint8_t packet_head;
    uint8_t packet_length[3];
    uint8_t packet_spi_parameter[8];
    uint8_t reserved[PACKET_FULL_LEN - 12];
    
}__attribute__((aligned(4)))	t_packet_Info;


typedef     struct
{
    uint8_t reserved_dummy[4];
    uint8_t fw_data[PACKET_FULL_LEN];

}__attribute__((aligned(4)))	t_boot_data_Info;


typedef     enum
{
    load_proc_start = 0,
    load_proc_length,
    load_proc_reserverd,
    load_proc_data

}t_load_proc;


typedef     enum
{
	load_mode_uart = 0,
    load_mode_spi

}t_load_mode;

typedef     struct
{
    uint32_t    fw_data_offset;
    uint32_t    fw_data_length;
    
    t_load_proc load_proc;
    t_load_mode load_mode;

    uint32_t    load_finish;
    uint32_t	load_addr;

}__attribute__((aligned(4)))	t_boot_Info;


typedef     enum
{
    monitor_flow = 0,
    monitor_err
}t_monitor_type;


typedef     struct
{
    uint32_t    count[MONITOR_BUFF_TYPE];
    uint32_t    windows[MONITOR_BUFF_TYPE][MONITOR_BUFF_LEN];
}t_monitor_Info;

typedef     enum
{
    monitor_flow_none = 0,
    monitor_flow_head,
    monitor_flow_length,
    monitor_flow_reserverd,
    monitor_flow_data,
    monitor_flow_finish,
    monitor_flow_jmp
}t_monitor_flow_type;

typedef     enum
{
	monitor_error_PktHead = 0xAF00,
	monitor_error_PktLength,
    monitor_error_default,
    monitor_error_status = 0xBF00
}t_monitor_err_type;


#define     MONITOR(type , val)        {                       	   \
     monitor_Info.windows[type][monitor_Info.count[type]] = (val); \
     if(monitor_Info.count[type] < MONITOR_BUFF_LEN)               \
        monitor_Info.count[type]++;                                \
                                      }

extern		volatile	uint32_t	g_FIRMWARE_CODE_ADDR;
#define		__Write_fw_data(offset , val)	\
	((*((volatile unsigned char*)(g_FIRMWARE_CODE_ADDR + offset))) = (val))


extern    	volatile	t_packet_Info   packet_Info;
extern    	volatile	t_boot_Info     boot_Info;
extern		volatile	t_monitor_Info	monitor_Info;

#endif




