#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/interrupt.h>


// 上半部：硬件中断上下文
static irqreturn_t key_handler(int irq, void *dev_id)
{
    pr_info("key_handler: irq=%d (thread context)\n", irq);
    return IRQ_WAKE_THREAD;
}

// 下半部：线程上下文
static irqreturn_t key_thread_fn(int irq, void *dev_id)
{
    pr_info("key_thread_fn: irq=%d (thread context)\n", irq);
    return IRQ_HANDLED;
}

static int key_irq_probe(struct platform_device *pdev)
{
    int irq, ret;

    irq = platform_get_irq(pdev, 0);
    if (irq < 0) {
        return irq;
    }

    // 注册线程化中断： IRQF_ONESHOT 必须设置
    ret = devm_request_threaded_irq(&pdev->dev, irq,
                                    key_handler,
                                    key_thread_fn,
                                    IRQF_TRIGGER_FALLING | IRQF_ONESHOT,
                                    "key_irq_thread", NULL);
    if (ret) {
        dev_err(&pdev->dev, "request_threaded_irq failed: %d\n", ret);
        return ret;
    }

    dev_info(&pdev->dev, "key_irq threaded probe success, irq=%d\n", irq);
    return 0;
}

static const struct of_device_id key_irq_match[] = {
    { .compatible = "my,button" },
    {}
};
MODULE_DEVICE_TABLE(of, key_irq_match);

static struct platform_driver key_irq_driver = {
    .probe = key_irq_probe,
    .driver = {
        .name = "key-irq-threaded",
        .of_match_table = key_irq_match,
    },
};
module_platform_driver(key_irq_driver);
MODULE_LICENSE("GPL");
