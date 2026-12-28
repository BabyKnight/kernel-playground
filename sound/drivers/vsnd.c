// SPDX-License-Identifier: GPL-2.0
/*
 * Vincent's dummy Soundcard
 *
 * Author: Vincent Hu <vincent.guohua.hu@gmail.com>
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/module.h>
#include <sound/core.h>
#include <sound/pcm.h>

static struct snd_card *v_card;
static struct snd_pcm *v_pcm;

/* PCM operations callback: open, close, params, transfer etc. */
static const struct snd_pcm_ops v_pcm_ops = {
};


static int __init v_pcm_drv_init(void)
{
	pr_info("vincent's dummy pcm device registered\n");
	return 0;
}


static void __exit v_pcm_drv_exit(void)
{
	pr_info("vincent's dummy pcm device unregistered\n");
}


module_init(v_pcm_drv_init);
module_exit(v_pcm_drv_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Vincent Hu");
MODULE_DESCRIPTION("Vincent's dummy soundcard driver");
