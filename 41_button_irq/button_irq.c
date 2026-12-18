#include <linux/module.h>
#include <linux/platform_device.h>
#include <linux/of.h>
#include <linux/interrupt.h>
#include <linux/gpio/consumer.h>

/* 中断处理函数（硬中断上下文，必须快速执行） */
static irqreturn_t key_irq_handler(int irq, void *dev_id)
{
    pr_info("IRQ triggered! irq=%d\n", irq);
    /* 没有下半部，直接返回 IRQ_HANDLED */
    return IRQ_HANDLED;
}

static int key_irq_probe(struct platform_device *pdev)
{
    int irq, ret;

    /* 从设备树获取中断号（platform_get_irq 内部调用 of_irq_get） */
    irq = platform_get_irq(pdev, 0);
    if (irq < 0)
        return irq;

    /* 注册中断：下降沿触发 */
    ret = devm_request_irq(&pdev->dev, irq, key_irq_handler,
                           IRQF_TRIGGER_FALLING,
                           "key_irq", NULL);
    if (ret) {
        dev_err(&pdev->dev, "request_irq failed: %d\n", ret);
        return ret;
    }

    dev_info(&pdev->dev, "key_irq probe success, irq=%d\n", irq);
    return 0;
}

static const struct of_device_id key_irq_match[] = {
    { .compatible = "my,button" },
    { /* sentinel */ }
};
MODULE_DEVICE_TABLE(of, key_irq_match);

static struct platform_driver key_irq_driver = {
    .probe  = key_irq_probe,
    .driver = {
        .name = "key-irq",
        .of_match_table = key_irq_match,
    },
};
module_platform_driver(key_irq_driver);
MODULE_LICENSE("GPL");