#!/usr/bin/awk -f

BEGIN {

	main();

}

function permutations(str, idx,     i, tmp) {

	# Base case: if idx reaches the size of the array,
	# add the permutation to the result
	if (idx > size) {
		res[resSize] = str;
		resSize++;
		return str;
	}

	# Permutations made by swapping each element
	# starting from index `idx`
	for (i = idx; i <= size; i++) {

		# Swap
		str = swap(str, idx, i);
		# Recursive call to create permutations
		str = permutations(idx + 1);

		# Backtracking
		str = swap(str, idx, i);
	}
	return str;
}

function main(   i) {

	arr = "123";
	resSize = 0;
	size = length(arr);

	arr = permutations(arr, 1);

	for (i = 0; i < resSize; i++) {
		printf "%s\n", res[i];
	}
}

# swap two chars by rebuilding the array.
function swap(arr, a, b,      s, n, i) {
	s = "";
	for (i = 1; i <= length(arr); i++) {
		n = (i == a ? b : i == b ? a : i);
		s = s substr(arr, n, 1);
	}
	return s;
}
