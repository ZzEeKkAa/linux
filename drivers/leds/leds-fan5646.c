#include <linux/init.h>
#include <linux/module.h>
#include <linux/gpio.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/io.h>
#include <linux/time.h>
#include <linux/device.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/platform_device.h>
#include <linux/moduleparam.h>
#include <linux/kernel.h>
#include <linux/mutex.h>
#include <linux/irqflags.h>

static struct class *fan5646_led_class = NULL; //announce fan5646 class
int is_slg = 0; //global flag for decide use Fan5646 or SLG solution
static DEFINE_MUTEX(led_mutex);

enum actions
{
    //min = 0,
    //close = 0,
    fixed = 1,
    fixed0 = 2,
    fixed1 = 3,
    fixed2 = 4,

    breath = 5,

    close = 10,

    breath0 = 11,
    breath1 = 12,
    breath2 = 13,
    breath3 = 14,
    breath4 = 15,
    breath5 = 16,
    breath6 = 17,
    breath7 = 18,
    breath8 = 19,
    breath9 = 20,



    max = 99
};

static long ledstatus;

static ssize_t fan5646_gpio_store(struct class *class, struct class_attribute *attr, const char *buf, size_t count);
static ssize_t fan5646_gpio_show(struct class *class, struct class_attribute *attr, char *buf);

void send_command(unsigned char addr, unsigned char data)
{
    int i;

    local_irq_disable();
    for (i = 0; i < 3; i++)
    {
        if (addr & (1 << i))
        {
            gpio_set_value(29,0); //write(fd, "0", 1);
            udelay(32);           //led_ndelay(8000);
            gpio_set_value(29,1); //write(fd, "1", 1);
            udelay(8);           //led_ndelay(1000);
        }
        else
        {
            gpio_set_value(29,0); //write(fd, "0", 1);
            udelay(8);           //led_ndelay(1000);
            gpio_set_value(29,1); //write(fd, "1", 1);
            udelay(32);           //led_ndelay(8000);
        }
    }
    for (i = 0; i < 8; i++)
    {
        if (data & (1 << i))
        {
            gpio_set_value(29,0); //write(fd, "0", 1);
            udelay(32);           //led_ndelay(8000);
            gpio_set_value(29,1); //write(fd, "1", 1);
            udelay(8);           //led_ndelay(1000);
        }
        else
        {
            gpio_set_value(29,0); //write(fd, "0", 1);
            udelay(8);           //led_ndelay(1000);
            gpio_set_value(29,1); //write(fd, "1", 1);
            udelay(32);           //led_ndelay(8000);
        }
    }
    gpio_set_value(29,0);         //write(fd, "0", 1);
    udelay(21);                   //led_ndelay(1000);
    gpio_set_value(29,1);         //write(fd, "1", 1);
    udelay(300);                  //led_ndelay(300 * 1000);
    local_irq_enable();
}

//fan5646 store funcion
static ssize_t fan5646_gpio_store(struct class *class, struct class_attribute *attr, const char *buf, size_t count)
{
    long type = simple_strtol(buf, NULL, 0);

    int lightness = 4; //set lightness level to 4 (the lightest)
    int control = ((lightness-1) << 2) << 4 | 1;

    mutex_lock(&led_mutex);
    ledstatus = type;

    switch(type)
    {
        case fixed:  // LED on with full brightness
            if(is_slg) //SLG solution
            {
                gpio_set_value(27,1);
            }
            else     //Fan5646 solution
            {
                lightness=4;
                control=((lightness-1) << 2) << 4 | 1;
                gpio_set_value(29,1);
                udelay(300);//led_ndelay(1000);
                send_command(0x0, 0x00);
                send_command(0x1, 0xF0);
                send_command(0x2, 0x55);
                send_command(0x3, 0x00);
                send_command(0x4, control);
            }
            gpio_set_value(29,0);
            break;

        case fixed0: // LED on with half brightness
            if(is_slg) //SLG solution
            {
                gpio_set_value(27,1);
                gpio_set_value(29,1);
            }
            else
            {
                lightness=2;
                control=((lightness-1) << 2) << 4 | 1;
                gpio_set_value(29,1);
                udelay(300);//led_ndelay(1000);
                send_command(0x0, 0x00);
                send_command(0x1, 0xF0);
                send_command(0x2, 0x55);
                send_command(0x3, 0x00);
                send_command(0x4, control);
                gpio_set_value(29,0);
            }
            break;

        case breath:
            if(is_slg) //SLG solution
            {
                gpio_set_value(27,0);
            }
            else
            {
                gpio_set_value(29,1);
                udelay(300);//led_ndelay(1000);
                send_command(0x0, 0x55);
                send_command(0x1, 0x55);
                send_command(0x2, 0x00);
                send_command(0x3, 0x00);
                send_command(0x4, 0x02);
                udelay(1000);//led_ndelay(1000 * 1000);
                send_command(0x0, (0x50)|7);  // set light time to 7
                send_command(0x1, (0x50)|3);  // set dark time to 3
                send_command(0x2, 0x55);
                send_command(0x3, 0x00);
                send_command(0x4, 0x42);
            }
            gpio_set_value(29,0);
            break;

        case close:
            if(is_slg) //SLG solution
            {
                gpio_set_value(27,0);
            }
            gpio_set_value(29,1);
            udelay(300);
            break;

        default:
            printk("Not Support!!!!\n");
            break;
    }

    mutex_unlock(&led_mutex);

    return strlen(buf);
}

//fan5646 show function
static ssize_t fan5646_gpio_show(struct class *class, struct class_attribute *attr, char *buf)
{
    int ret = 0;
    //printk("%d\n", ledstatus);
    mutex_lock(&led_mutex);
    ret = sprintf(buf, "%ld\n", ledstatus);
    mutex_unlock(&led_mutex);
    return ret;
}

//create fan5646_gpio class
static CLASS_ATTR(fan5646_gpio, 0664, fan5646_gpio_show, fan5646_gpio_store);

static int __init fan5646_init(void)
{
    int ret = 0;
    int gpio51, gpio52 = 0;

    mutex_init(&led_mutex);

    printk("========= Fan5646 LED Driver V2.2 ========\n");

    //gpio init
    ret = gpio_request(29,"fan5646_gpio");
    if (ret != 0)
    {
        pr_err("%s: gpio_request failed for gpio %d\n", __func__, 29);
        printk("ret = %d\n", ret);
        goto fail_gpio29_request;
    }
    else
    {
        gpio_direction_output(29,0); //change gpio 29 to output mode
    }

    /*Confirm HW ID to decide use Fan5646 or SLG LED solution
    |  gpio  | Fan5646 | SLG |
    ------------------------
    | gpio51 |    0    |  1  |
    | gpio52 |    0    |  1  |
    | gpio55 |    1    |  0  |
    | gpio67 |    1    |  0  |
    |Use gpio|    29   |27+29| */
    //HW ID gpio init
    ret = gpio_request(51,"HW_ID_3");
    if (ret != 0)
    {
        pr_err("%s: gpio_request failed for gpio %d\n", __func__, 51);
        goto fail_gpio51_request;
    }
    else
    {
        gpio_direction_input(51); //change gpio 51 to input mode
    }
    ret = gpio_request(52,"HW_ID_2");
    if (ret != 0)
    {
        pr_err("%s: gpio_request failed for gpio %d\n", __func__, 52);
        goto fail_gpio52_request;
    }
    else
    {
        gpio_direction_input(52); //change gpio 52 to input mode
    }

    gpio51 = gpio_get_value(51);
    gpio52 = gpio_get_value(52);

    if((gpio51==1) && (gpio52==1)) //if gpio51 & gpio52 == 1, Use SLG solution
    {
        is_slg = 1;

        //gpio init
        ret = gpio_request(27,"slg_gpio_27");
        if (ret != 0)
        {
            pr_err("%s: gpio_request failed for gpio %d\n", __func__, 27);
            goto fail_gpio27_request;
        }
        else
        {
            gpio_direction_output(27,0); //change gpio 27 to output mode
        }
    }
    gpio_free(51); //gpio free
    gpio_free(52);

    if (fan5646_led_class != NULL)
    {
        printk("=========Fan5646 class already exist========\n");
        goto fail_class_alredy_created;
    }
    fan5646_led_class = class_create(THIS_MODULE, "fan5646_led");
    if (IS_ERR(fan5646_led_class)) {
        ret = PTR_ERR(fan5646_led_class);
        printk(KERN_ERR "Can't register fan5646 class\n");
        goto fail_class_create;
    }
    ret = class_create_file(fan5646_led_class, &class_attr_fan5646_gpio);
    if (ret)
    {
        printk(KERN_ERR "%s:Fail to create fan5646 class file\n", __func__);
        goto fail_file_create;
    }

    return 0;
fail_file_create:
    class_destroy(fan5646_led_class);
fail_class_create:
fail_class_alredy_created:
    gpio_free(27);
fail_gpio27_request:
    gpio_free(52);
fail_gpio52_request:
    gpio_free(51);
fail_gpio51_request:
    gpio_free(29);
fail_gpio29_request:
    return ret;
}

static void __exit fan5646_exit(void)
{
    if (fan5646_led_class != NULL)
    {
        class_destroy(fan5646_led_class);
        fan5646_led_class = NULL;
        class_remove_file(fan5646_led_class, &class_attr_fan5646_gpio);
        //gpio free
        gpio_free(29);
        if(is_slg)
        {
            gpio_free(27);
        }
    }
    mutex_destroy(&led_mutex);
    printk("========Unregister Fan5646 Driver========\n");
}
module_init(fan5646_init);
module_exit(fan5646_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("TripleC");
MODULE_DESCRIPTION("This module is fan5646 V2.2");
