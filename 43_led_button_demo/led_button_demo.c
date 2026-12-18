#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/gpio/consumer.h>
#include <linux/interrupt.h>
#include <linux/delay.h>

struct key_led_data {
    struct gpio_desc *button;
    struct gpio_desc *led;
    bool on;
};

// 上半部
static irqreturn_t key_handler(int irq, void *dev_id)
{
    return IRQ_WAKE_THREAD;
}

// 下半部
static irqreturn_t key_thread_fn(int irq, void *dev_id)
{
    struct key_led_data *data = dev_id;

    // 消抖
    msleep(20);
    if (!gpiod_get_value(data->button)) {
        return IRQ_HANDLED;
    }

    data->on = !data->on;
    gpiod_set_value(data->led, data->on);
    pr_info("key_led: LED %s\n", data->on ? "on" : "off");
    return IRQ_HANDLED;
}

static int key_led_probe(struct platform_device *pdev)
{
    struct key_led_data *data;
    int irq, ret;

    data = devm_kzalloc(&pdev->dev, sizeof(*data), GFP_KERNEL);
    if (!data) {
        return -ENOMEM;
    }

    data->led = devm_gpiod_get(&pdev->dev, "led", GPIOD_OUT_LOW);
    if (IS_ERR(data->led)) {
        dev_err(&pdev->dev, "Failed to get LED\n");
        return PTR_ERR(data->led);
    }

    data->button = devm_gpiod_get(&pdev->dev, "button", GPIOD_IN);
    if (IS_ERR(data->button)) {
        dev_err(&pdev->dev, "Failed to get button\n");
        return PTR_ERR(data->button);
    }

    irq = platform_get_irq(pdev, 0);
    if (irq < 0) {
        return irq;
    }

    ret = devm_request_threaded_irq(&pdev->dev, irq, key_handler, key_thread_fn, 
            IRQF_TRIGGER_FALLING | IRQF_ONESHOT, "key_led", data);
    if (ret) {
        dev_err(&pdev->dev, "request_threaded_irq failed: %d\n", ret);
        return ret;
    }

    dev_info(&pdev->dev, "key_led ready, irq=%d\n", irq);
    return 0;
}

static const struct of_device_id key_led_match[] = {
    {.compatible = "my,button"},
    {}
};
MODULE_DEVICE_TABLE(of, key_led_match);

static struct platform_driver key_led_driver = {
    .probe = key_led_probe,
    .driver = {
        .name = "key-led",
        .of_match_table = key_led_match,
    },
};

module_platform_driver(key_led_driver);
MODULE_LICENSE("GPL");