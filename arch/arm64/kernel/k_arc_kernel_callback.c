/*
<:copyright-arcadyan
 Copyright 2012 Arcadyan Technology 
 All Rights Reserved. 
 
 Arcadyan Confidential; Need to Know only. Protected as an unpublished work.
 
 The computer program listings, specifications and documentation herein are
 the property of Arcadyan Technology and shall not be reproduced, copied,
 disclosed, or used in whole or in part for any reason without the prior
 express written permission of Arcadyan Technology
:>
*/

#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/errno.h>
#include <linux/proc_fs.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/ioctl.h>
#include <asm/uaccess.h>
#include <linux/ctype.h>
#include <linux/string.h>
#include <linux/kthread.h>
#include <linux/semaphore.h>
#include <linux/delay.h>
#include <linux/string.h>
#include <linux/platform_device.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/partitions.h>
#include <linux/mtd/physmap.h>
#include <linux/spi/spi.h>
#include <linux/spi/flash.h>
#include <linux/gpio.h>
#include <linux/input.h>
#include <linux/proc_fs.h>
#include <linux/if_ether.h>
#include <linux/k_arc_kernel_callback_def.h>		

_kOsixEventCrt_callback_type _kOsixEventCrt_callback_func;
_kOsixEventDel_callback_type _kOsixEventDel_callback_func;
_kOsixEventSend_callback_type _kOsixEventSend_callback_func;
_kOsixEventRecv_callback_type _kOsixEventRecv_callback_func;
_kOsixEventObtainID_callback_type _kOsixEventObtainID_callback_func;

_kOsixQueCrt_callback_type _kOsixQueCrt_callback_func;
_kOsixQueDel_callback_type _kOsixQueDel_callback_func;
_kOsixQueSend_callback_type _kOsixQueSend_callback_func;
_kOsixQueRecv_callback_type _kOsixQueRecv_callback_func;
_kOsixQueObtainID_callback_type _kOsixQueObtainID_callback_func;

_kOsixSemCrt_callback_type _kOsixSemCrt_callback_func;
_kOsixSemDel_callback_type _kOsixSemDel_callback_func;
_kOsixSemTake_callback_type _kOsixSemTake_callback_func;
_kOsixSemGive_callback_type _kOsixSemGive_callback_func;
_kOsixSemObtainID_callback_type _kOsixSemObtainID_callback_func;

int Event_Init_FLag=0;
int Sema_Init_Flag=0;
int Que_Init_FLag=0;

int _kOsixEventCrt_callback(char *event_name, unsigned int mask_bits, unsigned int init_value,_tOsixEventId *eventid){
	if(Event_Init_FLag && _kOsixEventCrt_callback_func!=NULL){
		return(_kOsixEventCrt_callback_func(event_name, mask_bits, init_value,eventid));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixEventDel_callback (_tOsixEventId eventid){
	if(Event_Init_FLag && _kOsixEventDel_callback_func!=NULL){
		return(_kOsixEventDel_callback_func(eventid));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixEventSend_callback (_tOsixEventId eventid, unsigned int events){
	if(Event_Init_FLag && _kOsixEventSend_callback_func!=NULL){
		return(_kOsixEventSend_callback_func(eventid,events));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixEventRecv_callback (_tOsixEventId eventid, unsigned int *result, unsigned int timeout){
	if(Event_Init_FLag && _kOsixEventRecv_callback_func!=NULL){
		return(_kOsixEventRecv_callback_func(eventid,result,timeout));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixEventObtainID_callback (char *event_name, _tOsixEventId *eventid){
	if(Event_Init_FLag && _kOsixEventObtainID_callback_func!=NULL){
		return(_kOsixEventObtainID_callback_func(event_name,eventid));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixQueCrt_callback(char *qmsg_name, unsigned int msg_unit_size, unsigned int max_no_of_msgs, _tOsixQId *qid){
	if(Que_Init_FLag && _kOsixQueCrt_callback_func!=NULL){
		return(_kOsixQueCrt_callback_func(qmsg_name,msg_unit_size,max_no_of_msgs,qid));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixQueDel_callback (_tOsixQId qid){
	if(Que_Init_FLag && _kOsixQueDel_callback_func!=NULL){
		return(_kOsixQueDel_callback_func(qid));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixQueSend_callback(_tOsixQId qid, char *pqmsg, unsigned int size){
	if(Que_Init_FLag && _kOsixQueSend_callback_func!=NULL){
		return(_kOsixQueSend_callback_func(qid,pqmsg,size));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixQueRecv_callback(_tOsixQId qid, void *pqmsg, unsigned int size , int timeout){
	if(Que_Init_FLag  && _kOsixQueRecv_callback_func!=NULL){
		return(_kOsixQueRecv_callback_func(qid,pqmsg,size,timeout));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixQueObtainID_callback(char *qmsg_name, _tOsixQId *qid){
	if(Que_Init_FLag && _kOsixQueObtainID_callback_func!=NULL){
		return(_kOsixQueObtainID_callback_func(qmsg_name,qid));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixSemCrt_callback(char *sema_name, _tOsixSemId *sema_id, int init_count){
	if(Sema_Init_Flag && _kOsixSemCrt_callback_func!=NULL){
		return(_kOsixSemCrt_callback_func(sema_name,sema_id,init_count));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}
int _kOsixSemDel_callback(_tOsixSemId sema_id){
	if(Sema_Init_Flag && _kOsixSemDel_callback_func!=NULL){
		return(_kOsixSemDel_callback_func(sema_id));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}
int _kOsixSemTake_callback(_tOsixSemId sema_id){
	if(Sema_Init_Flag && _kOsixSemTake_callback_func!=NULL){
		return(_kOsixSemTake_callback_func(sema_id));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixSemGive_callback(_tOsixSemId sema_id){
	if(Sema_Init_Flag && _kOsixSemGive_callback_func!=NULL){
		return(_kOsixSemGive_callback_func(sema_id));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}

int _kOsixSemObtainID_callback(char *sema_name, _tOsixSemId *sema_id){
	if(Sema_Init_Flag && _kOsixSemObtainID_callback_func!=NULL){
		return(_kOsixSemObtainID_callback_func(sema_name,sema_id));
	}
	printk("%s[%d] Not Ready !!\n",__FUNCTION__,__LINE__);
	return -99;
}


EXPORT_SYMBOL(_kOsixEventCrt_callback);
EXPORT_SYMBOL(_kOsixEventDel_callback);
EXPORT_SYMBOL(_kOsixEventSend_callback);
EXPORT_SYMBOL(_kOsixEventRecv_callback);
EXPORT_SYMBOL(_kOsixEventObtainID_callback);

void _kOsixEventRegister_callback(
	_kOsixEventCrt_callback_type _kOsixEventCrt_callback_fptr,
	_kOsixEventDel_callback_type _kOsixEventDel_callback_fptr,
	_kOsixEventSend_callback_type _kOsixEventSend_callback_fptr,
	_kOsixEventRecv_callback_type _kOsixEventRecv_callback_fptr,
	_kOsixEventObtainID_callback_type _kOsixEventObtainID_callback_fptr){
	_kOsixEventCrt_callback_func=_kOsixEventCrt_callback_fptr;
	_kOsixEventDel_callback_func=_kOsixEventDel_callback_fptr;
	_kOsixEventSend_callback_func=_kOsixEventSend_callback_fptr;
	_kOsixEventRecv_callback_func=_kOsixEventRecv_callback_fptr;
	_kOsixEventObtainID_callback_func=_kOsixEventObtainID_callback_fptr;
	Event_Init_FLag=1;
}

EXPORT_SYMBOL(_kOsixEventRegister_callback);



EXPORT_SYMBOL(_kOsixQueCrt_callback);
EXPORT_SYMBOL(_kOsixQueDel_callback);
EXPORT_SYMBOL(_kOsixQueSend_callback);
EXPORT_SYMBOL(_kOsixQueRecv_callback);
EXPORT_SYMBOL(_kOsixQueObtainID_callback);

void _kOsixQueRegister_callback(
	_kOsixQueCrt_callback_type _kOsixQueCrt_callback_fptr,
	_kOsixQueDel_callback_type _kOsixQueDel_callback_fptr,
	_kOsixQueSend_callback_type _kOsixQueSend_callback_fptr,
	_kOsixQueRecv_callback_type _kOsixQueRecv_callback_fptr,
	_kOsixQueObtainID_callback_type _kOsixQueObtainID_callback_fptr){
	_kOsixQueCrt_callback_func=_kOsixQueCrt_callback_fptr;
	_kOsixQueDel_callback_func=_kOsixQueDel_callback_fptr;
	_kOsixQueSend_callback_func=_kOsixQueSend_callback_fptr;
	_kOsixQueRecv_callback_func=_kOsixQueRecv_callback_fptr;
	_kOsixQueObtainID_callback_func=_kOsixQueObtainID_callback_fptr;
	Que_Init_FLag=1;
}

EXPORT_SYMBOL(_kOsixQueRegister_callback);


EXPORT_SYMBOL( _kOsixSemCrt_callback);
EXPORT_SYMBOL( _kOsixSemDel_callback);
EXPORT_SYMBOL( _kOsixSemTake_callback);
EXPORT_SYMBOL( _kOsixSemGive_callback);
EXPORT_SYMBOL( _kOsixSemObtainID_callback);

void _kOsixSemRegister_callback(
	_kOsixSemCrt_callback_type _kOsixSemCrt_callback_fptr,
	_kOsixSemDel_callback_type _kOsixSemDel_callback_fptr,
	_kOsixSemTake_callback_type _kOsixSemTake_callback_fptr,
	_kOsixSemGive_callback_type _kOsixSemGive_callback_fptr,
	_kOsixSemObtainID_callback_type _kOsixSemObtainID_callback_fptr){
	_kOsixSemCrt_callback_func=_kOsixSemCrt_callback_fptr;
	_kOsixSemDel_callback_func=_kOsixSemDel_callback_fptr;
	_kOsixSemTake_callback_func=_kOsixSemTake_callback_fptr;
	_kOsixSemGive_callback_func=_kOsixSemGive_callback_fptr;
	_kOsixSemObtainID_callback_func=_kOsixSemObtainID_callback_fptr;
	Sema_Init_Flag=1;
}

EXPORT_SYMBOL(_kOsixSemRegister_callback);

