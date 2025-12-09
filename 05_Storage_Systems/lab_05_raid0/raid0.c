#include <linux/module.h>
#include <linux/blk-mq.h>
#include <linux/blkdev.h>
#include <linux/vmalloc.h>

#define DRIVER_NAME "my_raid0"
#define DISK_SIZE_SECTORS 2048 /* 1MB total */
#define SECTOR_SIZE 512

/* We simulate 2 physical disks with 2 RAM buffers */
static u8 *disk_a_data;
static u8 *disk_b_data;

static struct gendisk *my_disk;
static struct blk_mq_tag_set tag_set;
static int major_number;

static blk_status_t my_queue_rq(struct blk_mq_hw_ctx *hctx, const struct blk_mq_queue_data *bd)
{
    struct request *rq = bd->rq;
    struct bio_vec bvec;
    struct req_iterator iter;
    loff_t pos = blk_rq_pos(rq); /* Sector number */
    void *buffer;

    blk_mq_start_request(rq);

    rq_for_each_segment(bvec, rq, iter) {
        size_t len = bvec.bv_len;
        buffer = page_address(bvec.bv_page) + bvec.bv_offset;
        
        /* 
         * RAID-0 STRIPING LOGIC:
         * Even sectors -> Disk A
         * Odd sectors  -> Disk B
         * (Simplified: assuming requests are aligned to sectors)
         */
        
        int i;
        for (i = 0; i < len / SECTOR_SIZE; i++) {
            loff_t current_sector = pos + i;
            u8 *target_disk;
            loff_t target_offset;

            if (current_sector % 2 == 0) {
                target_disk = disk_a_data;
                target_offset = (current_sector / 2) * SECTOR_SIZE;
            } else {
                target_disk = disk_b_data;
                target_offset = (current_sector / 2) * SECTOR_SIZE;
            }

            if (rq_data_dir(rq) == WRITE) {
                memcpy(target_disk + target_offset, buffer + (i * SECTOR_SIZE), SECTOR_SIZE);
            } else {
                memcpy(buffer + (i * SECTOR_SIZE), target_disk + target_offset, SECTOR_SIZE);
            }
        }
        pos += (len / SECTOR_SIZE);
    }

    blk_mq_end_request(rq, BLK_STS_OK);
    return BLK_STS_OK;
}

static struct blk_mq_ops my_mq_ops = {
    .queue_rq = my_queue_rq,
};

static const struct block_device_operations my_fops = {
    .owner = THIS_MODULE,
};

static int __init my_init(void)
{
    disk_a_data = vmalloc((DISK_SIZE_SECTORS / 2) * SECTOR_SIZE);
    disk_b_data = vmalloc((DISK_SIZE_SECTORS / 2) * SECTOR_SIZE);
    
    major_number = register_blkdev(0, DRIVER_NAME);
    
    tag_set.ops = &my_mq_ops;
    tag_set.nr_hw_queues = 1;
    tag_set.queue_depth = 128;
    tag_set.numa_node = NUMA_NO_NODE;
    tag_set.cmd_size = 0;
    tag_set.flags = BLK_MQ_F_SHOULD_MERGE;
    blk_mq_alloc_tag_set(&tag_set);

    my_disk = blk_mq_alloc_disk(&tag_set, NULL);
    my_disk->major = major_number;
    my_disk->first_minor = 0;
    my_disk->minors = 1;
    strcpy(my_disk->disk_name, "myraid0");
    my_disk->fops = &my_fops;
    set_capacity(my_disk, DISK_SIZE_SECTORS);

    add_disk(my_disk);
    printk(KERN_INFO "RAID-0 Driver Loaded: /dev/myraid0\n");
    return 0;
}

static void __exit my_exit(void)
{
    del_gendisk(my_disk);
    put_disk(my_disk);
    blk_mq_free_tag_set(&tag_set);
    unregister_blkdev(major_number, DRIVER_NAME);
    vfree(disk_a_data);
    vfree(disk_b_data);
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
