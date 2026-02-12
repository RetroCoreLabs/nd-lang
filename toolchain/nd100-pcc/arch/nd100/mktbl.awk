#!/usr/bin/awk -f


{
	if (length($0) == 0 || substr($1,1,1) == "#")
		next;

	if ($1 == "DEFITY") {
		typsz["CHAR"] = typsz["BOOL"] = typsz["INT"] = \
		typsz["LONG"] = typsz["SHORT"] = typsz["LONGLONG"] = \
		typsz["POINT"] = $2;
	} else if ($1 == "DEFFTY") {
		typsz["FLOAT"] = typsz["DOUBLE"] = typsz["LDOUBLE"] = $2;
	} else if ($1 == "TYPSZ") {
		if (substr($2, 1,4) == "PTR:")
			pszmod[$2] = $3;
		else {
			if (!($2 in typsz))
				error("type " $2 " undefined");
			typsz[$2] = $3;
		}
	} else if ($1 == "DEFAL") {
		;
	} else
		error("command " $1 " undefined");
}

function error(f     ) {
	printf "Line " NR ": " f "\n" >> "/dev/stderr";
	exit(1);
}
