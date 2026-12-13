#!/usr/bin/awk -f

#
# Create an array for all possible combinations of classes, telling
# whether it is possible to allocate one more element
function mkcolmap(base, clnum   )  {

	# Check "our own" class last.
	if (base == clnum)
		return mkcolmap(base, clnum+1);

	



#
# Manually construct layout.
# Class 0: A D T X
# Class 1: AD TX
# Class 2: ADT
# Class 3: TX
#
BEGIN {
	maxcl = 4;	# max classes
	class[0][0] = "A";
	class[0][1] = "D";
	class[0][2] = "T";
	class[0][3] = "X";

	class[1][0] = "AD";
	ovly[1][0] = "0;01";	# Class 1 elem 0 overlays with class 0; 0,1.
	class[1][1] = "TX";
	ovly[1][1] = "0;23";	# Class 1 elem 1 overlays with class 0; 2,3.

	class[2][0] = "ADT";
	ovly[2][0] = "0;012";	# Class 2 elem 0 overlays with class 0; 0,1,2

	class[3][0] = "TX";
	ovly[1][1] = "0;23";	# Class 3 elem 0 overlays with class 0; 2,3.

	foreach (i in class) {
		split(i, a, SUBSEP);
		clnum = a[1];
		
