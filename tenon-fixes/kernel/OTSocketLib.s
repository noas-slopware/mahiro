unasked:
	mr 3,31; lwz 4,2(28); bl unwanted; lha 0,16(31); b $1530
take_it:	lwz 4,2(28); b externalize
