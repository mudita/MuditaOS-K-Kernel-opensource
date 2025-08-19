/*-----------------------------------------------------------------------------
 File Name : zyt_info.c
 for kernel debug info
 Author : wangming
 Date : 2015-1-18
-----------------------------------------------------------------------------*/
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#define BUFFER_LEN 1024
static char zyt_info_buffer[BUFFER_LEN]={0};
static char *zyt_peripherals_LCD_name;

void zyt_info(char* content)
{
	unsigned int content_len,buffer_used;
	if(content == NULL) return;
	content_len = strlen(content);
	buffer_used = strlen(zyt_info_buffer);
	if((buffer_used + content_len) > BUFFER_LEN) return;
	strcat(zyt_info_buffer,content);
}

void zyt_info_s(char* c1){zyt_info(c1);zyt_info("\n");}
void zyt_info_s2(char* c1,char* c2){zyt_info(c1);zyt_info(c2);zyt_info("\n");}
void zyt_info_sx(char* c1,int x){char temp[50];sprintf(temp,"%s 0x%x",c1,x);zyt_info(temp);zyt_info("\n");}
void zyt_get_lcm_info(void *name)
{
	//printk("zyt_get_lcm_info name=%s\n", name);
	if(name == NULL) 
		return;
	zyt_peripherals_LCD_name = (char*)name;
	//printk("zyt_get_lcm_info zyt_peripherals_LCD_name=%s\n", zyt_peripherals_LCD_name);
}




void Sensor_GetSensor_Index_info(int sensorindex, char * sensor_name_index,int *true_false);
u32 zyt_get_error_number(void);
//char* Sensor_GetEsdcheck_info(void);
static int zyt_info_proc_show(struct seq_file *m, void *v) {
	char mSensor[32] = {0};
	char sSensor[32] = {0};
	int ret;
	Sensor_GetSensor_Index_info(0,mSensor,&ret);
	Sensor_GetSensor_Index_info(1,sSensor,&ret);
//	seq_printf(m, "[MainSensor] : %s\n[SubSensor] : %s\n%s\n%s\n",mSensor,sSensor,zyt_info_buffer,Sensor_GetEsdcheck_info());
	seq_printf(m, "[LCD] : %s\n[MainSensor] : %s\n[SubSensor] : %s\n%s\n\n",zyt_peripherals_LCD_name,mSensor,sSensor,zyt_info_buffer);

	return 0;
}

static int zyt_info_proc_open(struct inode *inode, struct file *file) {
 return single_open(file, zyt_info_proc_show, NULL);
}

static const struct file_operations zyt_info_proc_fops = {
 .owner = THIS_MODULE,
 .open = zyt_info_proc_open,
 .read = seq_read,
 .llseek = seq_lseek,
 .release = single_release,
};

static int __init zyt_info_proc_init(void) {
 proc_create("zyt_info", 0, NULL, &zyt_info_proc_fops);
 return 0;
}

static void __exit zyt_info_proc_exit(void) {
 remove_proc_entry("zyt_info", NULL);
}

MODULE_LICENSE("GPL");
module_init(zyt_info_proc_init);
module_exit(zyt_info_proc_exit);
