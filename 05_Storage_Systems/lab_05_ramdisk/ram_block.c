#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/vmalloc.h>
#include <linux/blk-mq.h>
#include <linux/blkdev.h>

#define DRIVER_NAME "my_ramdisk"
#define DISK_SIZE_SECTORS 1024 /* 512KB disk */
#define SECTOR_SIZE 512

static int major_number = 0;
static u8 *dev_data;
static struct gendisk *my_disk;
static struct blk_mq_tag_set tag_set;

/* The actual I/O operation */
static blk_status_t my_queue_rq(struct blk_mq_hw_ctx *hctx, const struct blk_mq_queue_data *bd)
{
    struct request *rq = bd->rq;
    struct bio_vec bvec;
    struct req_iterator iter;
    loff_t pos = blk_rq_pos(rq) * SECTOR_SIZE;
    void *buffer;

    blk_mq_start_request(rq);

    /* Iterate over all segments in the request */
    rq_for_each_segment(bvec, rq, iter) {
        size_t len = bvec.bv_len;
        buffer = page_address(bvec.bv_page) + bvec.bv_offset;

        if (rq_data_dir(rq) == WRITE) {
            memcpy(dev_data + pos, buffer, len);
        } else {
            memcpy(buffer, dev_data + pos, len);
        }
        pos += len;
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
    /* 1. Allocate memory for the disk */
    dev_data = vmalloc(DISK_SIZE_SECTORS * SECTOR_SIZE);
    if (!dev_data) return -ENOMEM;

    /* 2. Register Block Device */
    major_number = register_blkdev(0, DRIVER_NAME);
    if (major_number < 0) return major_number;

    /* 3. Initialize Tag Set (for blk-mq) */
    tag_set.ops = &my_mq_ops;
    tag_set.nr_hw_queues = 1;
    tag_set.queue_depth = 128;
    tag_set.numa_node = NUMA_NO_NODE;
    tag_set.cmd_size = 0;
    tag_set.flags = BLK_MQ_F_SHOULD_MERGE;
    blk_mq_alloc_tag_set(&tag_set);

    /* 4. Allocate Disk */
    my_disk = blk_mq_alloc_disk(&tag_set, NULL);
    my_disk->major = major_number;
    my_disk->first_minor = 0;
    my_disk->minors = 1;
    strcpy(my_disk->disk_name, "myramdisk");
    my_disk->fops = &my_fops;
    set_capacity(my_disk, DISK_SIZE_SECTORS);

    /* 5. Add Disk */
    add_disk(my_disk);
    printk(KERN_INFO "Ramdisk created: /dev/myramdisk\n");

    return 0;
}

static void __exit my_exit(void)
{
    del_gendisk(my_disk);
    put_disk(my_disk);
    blk_mq_free_tag_set(&tag_set);
    unregister_blkdev(major_number, DRIVER_NAME);
    vfree(dev_data);
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
