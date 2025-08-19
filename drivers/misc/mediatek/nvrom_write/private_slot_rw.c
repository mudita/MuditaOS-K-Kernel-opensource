#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/init.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/of_fdt.h>
#include <asm/setup.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/genhd.h> 
#include <asm/uaccess.h>
#include <linux/utsname.h>
#include <linux/platform_device.h>
#include <linux/blkdev.h>
#include <linux/buffer_head.h>
#include "private_slot_rw.h"
#include <linux/err.h>
#include <linux/gpio.h>
#include <linux/gpio/consumer.h>
#include <linux/leds.h>
#include <linux/of.h>
#include <linux/property.h>
#include <linux/slab.h>
//#include <mt-plat/mtk_partition.h>
#include <mt-plat/mtk_boot.h>
#include <mt-plat/mtk_boot_common.h>

static struct gendisk *disk;

static int emmc_lookup_partition(const char *part_name, sector_t *start, sector_t *nr_sect)
{
	dev_t devt;
	int partno;
	struct disk_part_iter piter;
	
	struct hd_struct *part = NULL;
	//int boot_type;

	if (!part_name)
		return -1;


	devt = blk_lookup_devt("mmcblk0", 0);

	disk = get_gendisk(devt, &partno);

	if (!disk || get_capacity(disk) == 0)
		return 0;

	disk_part_iter_init(&piter, disk, 0);
	while ((part = disk_part_iter_next(&piter))) {
		if (part->info && !strcmp(part->info->volname, part_name)) {
			get_device(part_to_dev(part));
			break;
		}
	}
	disk_part_iter_exit(&piter);

	if (likely(part)) {
		*start = (unsigned long long)part->start_sect;
		*nr_sect = (unsigned long long)part_nr_sects_read(part);
		printk("%s: start address: %llx, size =%llx\n", __func__,
			(*start)<<9, (*nr_sect)<<9);
	} else {
		pr_notice("%s: There is no %s partition info\n",
			__func__, part_name);
		return  -1;
	}

	return 0;
}
 
#define MMC_BLOCK_SIZE (4096)			//块区大小,一般是512,1k,4k
#define MMC_SECTOR_SIZE (512)			//扇区大小,一般是512

static int emmc_block_rw(int write, sector_t index, void *buffer, size_t len)
{
	struct block_device *bdev;
	struct buffer_head *bh = NULL;
	fmode_t mode = FMODE_READ;
	int err = -EIO;
	
	printk("%s: %d, enter \n", __func__,__LINE__);
	
	if (len > MMC_BLOCK_SIZE)
		return -EINVAL;
	
	bdev = bdget_disk(disk,0);
	if (!bdev)
		return -EIO;

	mode = write ? FMODE_WRITE : FMODE_READ;
	if (blkdev_get(bdev, mode, NULL)) {
		bdput(bdev);
		goto out;
	}

	set_blocksize(bdev, MMC_BLOCK_SIZE);
	
	bh = __getblk(bdev, index, MMC_BLOCK_SIZE);
	if (bh) {
		clear_buffer_uptodate(bh);
		get_bh(bh);
		lock_buffer(bh);
		bh->b_end_io = end_buffer_read_sync;
		submit_bh(REQ_OP_READ,0, bh);
		wait_on_buffer(bh);
		pr_err("emmc read sucess!!\n");
		if (unlikely(!buffer_uptodate(bh))) {
			pr_err("emmc read error!!\n");
			goto out;
		}
		if (write) {
			lock_buffer(bh);
			memcpy(bh->b_data, buffer, len);
			bh->b_end_io = end_buffer_write_sync;
			get_bh(bh);
			submit_bh(REQ_OP_WRITE,0, bh);
			wait_on_buffer(bh);
			pr_err("emmc go to write sucess!!\n");
			if (unlikely(!buffer_uptodate(bh))) {
				pr_err("emmc write error!!\n");
				goto out;
			}
		} else {
			memcpy(buffer, bh->b_data, len);
			pr_err("chenjindongemmc write sucess!!\n");
		}
		err = 0;
	} else {
		pr_info("%s error\n", __func__);
	}
	
	printk("%s: %d,lantian\n", __func__,__LINE__);
	
out:
	brelse(bh);
	blkdev_put(bdev, mode);
 
	return err;
}
 
int emmc_partition_rw(const char *part_name, int write, loff_t offset,void *buffer, size_t len)
{
	int ret = 0;
	sector_t index;
	void *p = buffer;
	sector_t start=0, nr_sect=0;
	
	printk("%s:%d,enter \n", __func__,__LINE__);
	
	if (buffer == NULL)
		return -EINVAL;
	if (offset % MMC_BLOCK_SIZE) {
		printk("[mzss]%s: offset(%lld) unalign to %d Byte!\n", __func__, offset,MMC_BLOCK_SIZE);
		return -EINVAL;
	}
	
	ret = emmc_lookup_partition(part_name, &start, &nr_sect);
	if (ret == -1) {
		printk("[mzss]%s: can't find eMMC partition(%s)\n", __func__, part_name);
		return -ENODEV;
	}

	if (offset < 0 || (offset + len) >= nr_sect * MMC_SECTOR_SIZE) {
		printk("[mzss]%s: access area exceed parition(%s) range.\n", __func__, part_name);
		return -EINVAL;
	}
 
	index = start + (offset / MMC_SECTOR_SIZE);
	index = index * MMC_SECTOR_SIZE / MMC_BLOCK_SIZE; //需要把扇区数转换为块区数，即需要读写的块编
	while (len > 0) {
		size_t size = len;
 
		if (size > MMC_BLOCK_SIZE)
			size = MMC_BLOCK_SIZE;
 
		ret = emmc_block_rw(write, index, p, size);
		if (ret) {
			printk("[mzss]%s (%lu) error %d\n", __func__, (unsigned long)len, ret);
			break;
		}
 
		len -= size;
		if(len > 0){
			index++;
			p += MMC_BLOCK_SIZE;
		}
	}
	
	printk("%s: %d, end  \n", __func__,__LINE__);
	
	return ret;
}
EXPORT_SYMBOL(emmc_partition_rw);