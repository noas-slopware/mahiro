set_end:
	mflr 0; bcl 20,31,1f
1:	mflr 4; mtlr 0; addi 4,4,zeros_-1b; b seteof
