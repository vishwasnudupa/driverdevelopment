#include <linux/module.h>
#include <linux/netfilter.h>
#include <linux/netfilter_ipv4.h>
#include <linux/ip.h>
#include <linux/icmp.h>

#define DRIVER_NAME "my_firewall"

/*
 * Lab: Netfilter Firewall
 * 
 * Goal: Drop all ICMP (Ping) packets.
 */

static struct nf_hook_ops nfho;

unsigned int hook_func(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
{
    struct iphdr *iph;
    struct icmphdr *icmph;

    if (!skb) return NF_ACCEPT;

    iph = ip_hdr(skb);
    if (iph->protocol == IPPROTO_ICMP) {
        printk(KERN_INFO "Firewall: Dropping ICMP packet from %pI4\n", &iph->saddr);
        return NF_DROP;
    }

    return NF_ACCEPT;
}

static int __init my_init(void)
{
    nfho.hook = hook_func;
    nfho.hooknum = NF_INET_PRE_ROUTING; /* Catch packets before they enter the OS */
    nfho.pf = PF_INET;                  /* IPv4 */
    nfho.priority = NF_IP_PRI_FIRST;    /* High priority */

    nf_register_net_hook(&init_net, &nfho);
    printk(KERN_INFO "Firewall: Loaded. Pings should fail now.\n");
    return 0;
}

static void __exit my_exit(void)
{
    nf_unregister_net_hook(&init_net, &nfho);
    printk(KERN_INFO "Firewall: Unloaded.\n");
}

module_init(my_init);
module_exit(my_exit);
MODULE_LICENSE("GPL");
