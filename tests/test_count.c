// SPDX-License-Identifier: GPL-2.0-only
#include <stdio.h>
#include <errno.h>
#include <assert.h>
#include <limits.h>
#include "count.h"
int main(void) {
	long v=0;
	assert(gb_rpm(0,&v)==-ENODATA);
	for (unsigned int i=1;i<65535;i++) {
		assert(gb_rpm(i,&v)==0 && v==1350000L/(2*i));
	}
	assert(gb_rpm(65535,&v)==0 && v==0);
	assert(gb_rpm(65536,&v)==-EIO && gb_rpm(ULLONG_MAX,&v)==-EIO);
	assert(gb_rpm(450,&v)==0 && v==1500);
	puts("PASS all 65536 counters and two out-of-range values");
	for(int i=0;i<256;i++){
		assert(!gb_temp(i,&v) && v==1000L*(signed char)i);
		for(int ch=0;ch<5;ch++){
			for(int j=0;j<(ch<3?2:256);j++){
				assert(!gb_control(ch,j,i,&v));
				assert(v==((ch<3?j:(j>>7))?2:(i<255?1:0)));
			}
		}
	}
	assert(gb_control(-1,0,1,&v)<0 && gb_control(5,0,1,&v)<0);
	assert(gb_control(0,2,1,&v)<0 && gb_control(3,256,1,&v)<0);
	assert(gb_control(0,0,-1,&v)<0 && gb_control(4,2,256,&v)<0);
	assert(gb_temp(-1,&v)<0 && gb_temp(256,&v)<0);
	puts("PASS all 256 signed temperatures and 132608 control/duty combinations, 8 invalid values");
	return 0;
}
