/* Kernel module to match the port-ranges, trigger related port-ranges, 
  * and alters the destination to a local IP address. 
  * 
  * Copyright (C) 2003, CyberTAN Corporation 
  * All Rights Reserved. 
  * 
  * Description: 
  *   This is kernel module for port-triggering. 
  * 
  *   The module follows the Netfilter framework, called extended packet  
  *   matching modules.  
  */ 

/*2012-08-02: Zhijian modify for multiple port range*/
  
#include <linux/types.h> 
#include <linux/ip.h> 
#include <linux/tcp.h> 
#include <linux/timer.h> 
#include <linux/module.h> 
#include <linux/netfilter.h> 
#include <linux/netdevice.h> 
#include <linux/if.h> 
#include <linux/inetdevice.h> 
#include <linux/version.h>
#include <net/protocol.h> 
#include <net/checksum.h> 
 
#include <linux/netfilter_ipv4.h>
#include <net/netfilter/nf_nat.h>
#include <linux/netfilter_ipv4/ip_tables.h>
#include <linux/netfilter_ipv4/ipt_TRIGGER.h>
#include <net/netfilter/nf_conntrack.h>

MODULE_LICENSE("GPL");

static DEFINE_RWLOCK(trigger_lock);

#if 0
#define DEBUGP printk 
#else 
#define DEBUGP(format, args...) 
#endif 

#if 0 //not using it, because it seen do nothing
extern void
del_conntrack_by_trigger_info(u_int8_t proto,
		union nf_conntrack_man_proto begin,
		union nf_conntrack_man_proto end,
		unsigned long bit, unsigned long present
		);
#endif

struct ipt_trigger { 
        struct list_head list;          /* Trigger list */ 
        struct timer_list timeout;      /* Timer for list destroying */ 
        u_int32_t srcip;                /* Outgoing source address */ 
        u_int32_t dstip;                /* Outgoing destination address */ 
        u_int8_t mproto;               /* Trigger protocol */ 
        u_int16_t mport[2];     			/* Trigger port range */ 
        u_int8_t rproto[MAX_TRIG_RANGE];        /* Related protocol */ 
        u_int16_t rport[MAX_TRIG_RANGE][2];     /* Port range to map related destination port range to */ 
       u_int8_t reply;                 /* Confirm a reply connection */ 
}; 
 
LIST_HEAD(trigger_list); 
//DECLARE_LOCK(ip_trigger_lock); 

#if 1 //disable timer refresh, because can not solve to refresh this timer in conntrack source code hacking
static void trigger_refresh(struct ipt_trigger *trig, unsigned long extra_jiffies) 
{ 
   DEBUGP("%s: \n", __FUNCTION__); 
    WARN_ON(!trig); 
	  write_lock_bh(&trigger_lock);
    /* Need del_timer for race avoidance (may already be dying). */ 
     if (del_timer(&trig->timeout)) { 
        trig->timeout.expires = jiffies + extra_jiffies; 
        add_timer(&trig->timeout); 
    } 
 
		write_unlock_bh(&trigger_lock);
} 
#endif

static void __del_trigger(struct ipt_trigger *trig) 
{ 
    DEBUGP("%s: \n", __FUNCTION__); 
    WARN_ON(!trig); 
 
     /* delete from 'trigger_list' */ 
    list_del(&trig->list); 
    kfree(trig); 
} 

#if 1 //disable timer refresh, because can not solve to refresh this timer in conntrack source code hacking
#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0)
static void trigger_timeout(struct timer_list * list)
#else
static void trigger_timeout(unsigned long ul_trig)
#endif
{ 
    #if LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0)
    struct ipt_trigger *trig= from_timer(trig, list, timeout);
    #else
    struct ipt_trigger *trig= (void *) ul_trig;
    #endif
 
    DEBUGP("trigger list %p timed out\n", trig); 
		write_lock_bh(&trigger_lock);
    __del_trigger(trig); 
	  write_unlock_bh(&trigger_lock);
} 
#endif

static unsigned int 
add_new_trigger(u_int32_t srcip, u_int8_t mproto, const struct ipt_trigger_info *info) 
{ 
	struct ipt_trigger *new; 
	//union nf_conntrack_man_proto min, max;
	//int i;

	DEBUGP("!!!!!!!!!!!! %s !!!!!!!!!!!\n", __FUNCTION__); 
	write_lock_bh(&trigger_lock);
	new = (struct ipt_trigger *)kmalloc(sizeof(struct ipt_trigger), GFP_ATOMIC); 

	if (!new)
	{ 
		write_unlock_bh(&trigger_lock);
		DEBUGP("%s: OOM allocating trigger list\n", __FUNCTION__); 
		return -ENOMEM; 
	} 
	memset(new, 0, sizeof(*new)); 
	INIT_LIST_HEAD(&new->list); 
	new->srcip = srcip;
	new->mproto = mproto;
	memcpy(new->mport, info->mport, sizeof(info->mport));
	memcpy(new->rproto, info->proto, sizeof(info->proto));
	memcpy(new->rport, info->rport, sizeof(info->rport));

	/* add to global table of trigger */
	list_add (&new->list, &trigger_list);
	
	/* add and start timer if required */
#if 1  //disable timer refresh, because can not solve to refresh this timer in conntrack source code hacking

	#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0)
	timer_setup(&new->timeout, trigger_timeout, 0);
	#else
	init_timer(&new->timeout); 
	new->timeout.data = (unsigned long)new;
	new->timeout.function = trigger_timeout;
	#endif
	new->timeout.expires = jiffies + (TRIGGER_TIMEOUT * HZ);
	add_timer(&new->timeout); 
#endif

	write_unlock_bh(&trigger_lock);
#if 0	//disable this source code, because it seen do nothing
	//if(trig->rproto == IPPROTO_UDP)
	{
		for(i = 0; i < MAX_TRIG_RANGE; i ++)
		{
			min.all = info->rport[i][0];
			max.all = info->rport[i][1];
			if(max.all == 0)
			{
				max.all = min.all;
			}
			if(min.all > 0)
			{
				del_conntrack_by_trigger_info(IPPROTO_UDP/*trig->rproto*/, min, max, IPS_SEEN_REPLY_BIT, 0);
			}
		}
	}
#endif
	return 0; 
} 
 
static inline int trigger_out_matched(const struct ipt_trigger *i, 
        const u_int16_t proto, const u_int16_t dport) 
{ 
    DEBUGP("%s: i=%p, proto= %d, dport=%d.\n", __FUNCTION__, i, proto, dport); 
    DEBUGP("%s: trigger out mproto= %d, mport[0..1]=%d, %d.\n", __FUNCTION__,  
            i->mproto, i->mport[0], i->mport[1]);
 
    return ((i->mproto == proto) && (i->mport[0] <= dport)  
            && (i->mport[1] >= dport)); 
} 
 
static unsigned int 
trigger_out(struct sk_buff **pskb, const struct xt_action_param *par) 
{ 
    const struct ipt_trigger_info *info = par->targinfo; 
    struct ipt_trigger *entry; 
    const struct iphdr *iph = ip_hdr(*pskb); //(*pskb)->nh.iph; 
    struct tcphdr *tcph = (void *)iph + iph->ihl*4;     /* Might be TCP, UDP */ 
 
    DEBUGP("############# %s ############\n", __FUNCTION__); 
    /* Check if the trigger range has already existed in 'trigger_list'. */ 
	list_for_each_entry(entry, &trigger_list, list){
		if (trigger_out_matched(entry, iph->protocol,ntohs(tcph->dest))) {
        /* Yeah, it exists. We need to update(delay) the destroying timer. */
#if 1 //disable timer refresh, because can not solve to refresh this timer in conntrack source code hacking
        trigger_refresh(entry, TRIGGER_TIMEOUT * HZ); 
#endif
        /* In order to allow multiple hosts use the same port range, we update 
           the 'saddr' after previous trigger has a reply connection. */ 
		if (entry->reply) 
		{
			entry->srcip = iph->saddr;
			entry->reply = 0;
		}
		return XT_CONTINUE;        /* We don't block any packet. */
		}
	}
	DEBUGP("############# %s ############  not found the entry\n", __FUNCTION__);
	/* Create new trigger */ 
	add_new_trigger(iph->saddr, iph->protocol, info); /* Add the new 'trig' to list 'trigger_list'. */ 
	return XT_CONTINUE;        /* We don't block any packet. */ 
} 
 
static inline int trigger_in_matched(const struct ipt_trigger *i, 
        const u_int16_t proto, const u_int16_t dport) 
{ 
	int n;

	for(n = 0; n < MAX_TRIG_RANGE; n ++)
    {
	    DEBUGP("%s: i=%p, proto= %d, dport=%d.\n", __FUNCTION__, i, proto, dport); 
	    DEBUGP("%s: trigger in rproto= %d, rport[0..1]=%d, %d.\n", __FUNCTION__,  
	           i->rproto[n], i->rport[n][0], i->rport[n][1]);
	 
	    if((i->rproto[n] == proto || i->rproto[n] == 0) && (i->rport[n][0] <= dport)  
	            && (i->rport[n][1] >= dport))
        {
			return n;
        }
    }
    return -1;
} 
 
static unsigned int 
trigger_in(struct sk_buff **pskb, const struct xt_action_param *par)
{ 
    struct ipt_trigger *entry; 
    const struct iphdr *iph = ip_hdr(*pskb); //(*pskb)->nh.iph; 
    struct tcphdr *tcph = (void *)iph + iph->ihl*4;     /* Might be TCP, UDP */ 
    /* Check if the trigger-ed range has already existed in 'trigger_list'. */ 
	list_for_each_entry(entry, &trigger_list, list){
        if (trigger_in_matched(entry, iph->protocol,ntohs(tcph->dest)) >= 0) {
	        /* Yeah, it exists. We need to update(delay) the destroying timer. */
#if 1 //disable timer refresh, because can not solve to refresh this timer in conntrack source code hacking
	        trigger_refresh(entry, TRIGGER_TIMEOUT * HZ); 
#endif
	        return NF_ACCEPT;       /* Accept it, or the imcoming packet could be  
	                                   dropped in the FORWARD chain */ 
		} 
	} 
    return XT_CONTINUE;        /* Our job is the interception. */ 
} 
 
static unsigned int 
trigger_dnat(struct sk_buff **pskb, const struct xt_action_param *par) 
{ 
    struct ipt_trigger *entry; 
    const struct iphdr *iph = ip_hdr(*pskb); //(*pskb)->nh.iph; 
    struct tcphdr *tcph = (void *)iph + iph->ihl*4;     /* Might be TCP, UDP */ 
    struct nf_conn *ct; 
    enum ip_conntrack_info ctinfo; 
    //const struct nf_nat_multi_range_compat *mr=par->targinfo; 
	#if LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0)
	struct nf_nat_range2 newrange;
	#else
	struct nf_nat_range newrange;
	#endif
	union nf_conntrack_man_proto min, max;
	int idx;
 
    WARN_ON(xt_hooknum(par) != NF_INET_PRE_ROUTING); 
    /* Check if the trigger-ed range has already existed in 'trigger_list'. */ 
	list_for_each_entry(entry, &trigger_list, list){
		idx = trigger_in_matched(entry, iph->protocol,ntohs(tcph->dest));
		if(idx >= 0)
		{
			if (!entry->srcip)
				return XT_CONTINUE;
				
		    entry->reply = 1;   /* Confirm there has been a reply connection. */ 
		    ct = nf_ct_get(*pskb, &ctinfo); 
		    WARN_ON(!ct || (ctinfo != IP_CT_NEW)); 
		 
		    DEBUGP("%s: got triger info\n", __FUNCTION__); 
		    
			/* Alter the destination of incoming packet. */ 
			min.udp.port = entry->rport[idx][0];
			max.udp.port = entry->rport[idx][1];

			newrange.flags = NF_NAT_RANGE_MAP_IPS;
			newrange.min_addr.ip = entry->srcip;
			newrange.max_addr.ip = entry->srcip;
			newrange.min_proto = min;
			newrange.max_proto = max;

			/* Hand modified range to generic setup. */ 
			return  nf_nat_setup_info(ct, &newrange, NF_NAT_MANIP_DST/*par->hooknum*/); 
		}
	}
	
	return XT_CONTINUE;    /* We don't block any packet. */
} 
 
static unsigned int 
target_trigger(struct sk_buff *skb, const struct xt_action_param *par)
{

    const struct ipt_trigger_info *info = par->targinfo; 
    const struct iphdr *iph = ip_hdr(skb);  //(*pskb)->nh.iph; 
    struct sk_buff *pskb = (struct sk_buff *)skb;
     
    /* The Port-trigger only supports TCP and UDP. */ 
    if ((iph->protocol != IPPROTO_TCP) && (iph->protocol != IPPROTO_UDP)) 
        return XT_CONTINUE; 
 
	 DEBUGP("%s: %s type = %s\n", __FUNCTION__,
 			(iph->protocol == IPPROTO_TCP) ? "tcp" : "udp",
			 (info->type == IPT_TRIGGER_DNAT) ? "dnat" : 
			 (info->type == IPT_TRIGGER_IN) ? "in" : "out"); 

    if (info->type == IPT_TRIGGER_OUT) 
        return trigger_out(&pskb, par); 
    else if (info->type == IPT_TRIGGER_IN) 
        return trigger_in(&pskb, par); 
    else if (info->type == IPT_TRIGGER_DNAT) 
        return trigger_dnat(&pskb, par); 
    return XT_CONTINUE; 

}

static int
checkentry_trigger(const struct xt_tgchk_param *par)
{ 
        const struct ipt_trigger_info *info = par->targinfo; 
        struct list_head *cur_item, *tmp_item; 
        int i;
 
         if ((strcmp(par->table, "mangle") == 0)) { 
                DEBUGP("trigger_check: bad table `%s'.\n", par->table); 
                return -EINVAL; 
        } 
        if (par->hook_mask & ~((1 << NF_INET_PRE_ROUTING) | (1 << NF_INET_FORWARD))) { 
                DEBUGP("trigger_check: bad hooks %x.\n", par->hook_mask); 
                return -EINVAL; 
        } 

		for(i = 0; i < MAX_TRIG_RANGE; i ++)
        {
	        if (info->proto[i])
	        { 
				if (info->proto[i] != IPPROTO_TCP && info->proto[i] != IPPROTO_UDP) { 
				    DEBUGP("trigger_check: bad proto %d.\n", info->proto[i]); 
				    return -EINVAL; 
				} 
				
				if (info->type == IPT_TRIGGER_OUT) { 
					if (!info->rport[i][0]) { 
						DEBUGP("trigger_check: Try 'iptbles -j TRIGGER -h' for help.\n"); 
					   return -EINVAL; 
					} 
				} 
	        } 
        }
        
		if (info->type == IPT_TRIGGER_OUT)
		{ 
			if (!info->mport[0])
			{ 
				DEBUGP("trigger_check: Try 'iptbles -j TRIGGER -h' for help.\n"); 
			   return -EINVAL; 
			} 
		} 
 
        /* Empty the 'trigger_list' */ 
        list_for_each_safe(cur_item, tmp_item, &trigger_list) { 
            struct ipt_trigger *trig = (struct ipt_trigger *)cur_item; 
 
            DEBUGP("%s: list_for_each_safe(): %p.\n", __FUNCTION__, trig); 
            del_timer(&trig->timeout); 
            __del_trigger(trig); 
        } 
 
        return 0; 
} 
 
 
static struct xt_target ipt_trigger_reg = {  
        .name           = "TRIGGER", 
	.family         = NFPROTO_IPV4,
	.target         = target_trigger,  
        .targetsize     = sizeof(struct ipt_trigger_info), 
	.hooks		= (1 << NF_INET_PRE_ROUTING) | (1 << NF_INET_FORWARD),
        .checkentry     = checkentry_trigger, 
        .me             = THIS_MODULE, 
}; 
 
static int __init init(void) 
{ 
        return xt_register_target(&ipt_trigger_reg); 
} 
 
static void __exit fini(void) 
{ 
         xt_unregister_target(&ipt_trigger_reg); 
} 
 
module_init(init); 
module_exit(fini); 
