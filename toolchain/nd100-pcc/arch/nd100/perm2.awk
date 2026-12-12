#!/usr/bin/awk -f

BEGIN {
	mkperm(res, ARGV[1]+0, ARGV[2]+0);

	for (i = 0; i in res; i++)
		print "i " i " res[i] " res[i];
}


# find bit from back
function rindex(ary, bit, ebit,     i) {
	for (i = ebit; i > 0; i--)
		if (ary[i] == bit)
			return i;
	return -1;
}

function swap(arr, p, q,     i, v) {
	v = arr[p];
	arr[p] = arr[q];
	arr[q] = v;
}

function prbits(ary, totbits,      i) {
	for (i = 1; i <= totbits; i++)
		printf "%d", ary[i];
	print "";
}

#
# Create all permutations of 0 and 1 in totbits.  nbits is bits set.
#
function mkperm(res, nbits, totbits,    ary, cnt, i, p) {

	print "Making permutations of " nbits " bits in total " totbits " bits";

	delete res;
	cnt = 0;

	# Create array of bits set and cleared.
	for (i = 1; i <= totbits; i++) {
		ary[i] = i <= nbits;
		res[cnt] = res[cnt] ary[i];
	}
	cnt++;

	for (;;) {
	
		# search for right-most set bit.
		p = rindex(ary, "1", totbits);
	
		if (p == totbits) {	# rightmost
			p = rindex(ary, "0", p-1);
			if ((p = rindex(ary, "1", p-1)) < 0)
				break;
			swap(ary, p, p+1);
			h = p+2;
			i = totbits;
			while (h < i && ary[i] == "1") {
				swap(ary, h, i);
				h++;
				i--;
			}
		} else
			swap(ary, p, p+1);
		for (i = 1; i <= totbits; i++)
			res[cnt] = res[cnt] ary[i];
		cnt++;
	}
}
