/* Bug: Cannot generate code, op U* (UMUL)
 * Pattern: rhs() function with float struct array accesses fails when
 * spline() function with heavy float math is in the same compilation unit.
 * rhs() works standalone (see test 383). The spline() function's complexity
 * causes a compiler state leak that breaks codegen for rhs().
 * Specifically, spline() needs both for-loops with the ternary
 * corr = end?2*s+u:zero in the second loop to trigger the failure.
 * From spline.c line 152.
 */
struct proj { int lbf,ubf; float a,b,lb,ub,quant,mult,val[10]; } x,y;
float *diag, *r;
int n;
float zero = 0.;

float
rhs(i)
int i;
{
	int i_;
	double zz;
	i_ = i==n-1?0:i;
	zz = (y.val[i]-y.val[i-1])/(x.val[i]-x.val[i-1]);
	return(6*((y.val[i_+1]-y.val[i_])/(x.val[i+1]-x.val[i]) - zz));
}

/* This function must be present to trigger the bug in rhs() above */
spline()
{
	float d,s,u,v,hi,hi1,a;
	float D2yi,D2yi1,D2yn1;
	int end;
	float corr;
	int i;
	for(i=0;++i<n;){
		hi = x.val[i]-x.val[i-1];
		hi1 = x.val[i+1]-x.val[i];
		u = u-s*s/d;
		v = v-s*r[i-1]/d;
		r[i] = rhs(i)-hi*r[i-1]/d;
		s = -hi*s/d;
		a = 2*(hi+hi1);
		diag[i] = d = i==1? a: a - hi*hi/d;
	}
	for(i=n;--i>=0;){
		end = i==n-1;
		hi1 = x.val[i+1]-x.val[i];
		D2yi1 = D2yi;
		if(i>0){
			hi = x.val[i]-x.val[i-1];
			corr = end?2*s+u:zero;
			D2yi = (r[i]-hi1*D2yi1-s*D2yn1)/(diag[i]+corr);
			if(end) D2yn1 = D2yi;
		}
	}
	return(1);
}

main()
{
	return 0;
}
