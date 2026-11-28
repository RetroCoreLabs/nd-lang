# A set relation with a side worked out first, and the registers behind it (2026-11-28)

Measured on PLANC-500 G under nd500x with `tools/oracle/planc500-oracle.sh` (the compile only; the listings
are what was read). Sets of one word, `TYPE nset = INTEGER RANGE (0:20) SET`, `odds := (1,3,5)`,
`evens := (0,2,4)`.

## 1. Where the words of the operands lie (probes `be/NH06`, `be/NH02`)

NH06 line 12, `(odds OR evens) = odds =: f` (left side worked out):

    W1 := odds ; W1 OR evens
    W STZ B.54B:S          the flag
    W1 =: B.64B:S          the left side, into a word of the pool
    W STZ B.60B:S          the count
    W2 := B.60B:S ; BY1 := B.64B(W2) ; BY3 := odds(W2) ...

NH06 line 14, `(odds OR evens) = (evens OR odds) =: f3` (both sides; left in W4, right in W1):

    W4 := odds ; W4 OR evens ; W1 := evens ; W1 OR odds
    W STZ B.54B:S ; W1 =: B.64B:S ; W4 =: B.70B:S ; W STZ B.60B:S
    W2 := B.60B:S ; BY1 := B.70B(W2) ; BY3 := B.64B(W2) ...

NH02 line 13, the same relation at the start of an inner routine (left in W1, right in W2):

    W1 := odds ; W1 OR evens ; W2 := evens ; W2 OR odds
    W STZ B.64B:S ; W1 =: B.74B:S ; W2 =: B.100B:S ; W STZ B.70B:S
    W2 := B.70B:S ; BY1 := B.74B(W2) ; BY3 := B.100B(W2) ...

Rule: flag word, count word, then one word per held register in the order of the register numbers.

## 2. Which register comes next behind the loop (probes NHQ1, NHQ2, NHQ3, not kept)

Three throw-away probes, each a routine with eight INTEGER locals `a b c e h i j k` (B.34B to B.70B) and

    line 10:  NHQ1 odds = evens =: f
              NHQ2 odds = (odds AND evens) =: f
              NHQ3 (odds OR evens) = odds =: f
    line 11:  (a*b) + ((c*e) + ((h*i) + (j*k))) =: g

Line 11 is the same in all three:

    W4 := B.34B:S ; W4 * B.40B:S
    W1 := B.44B:S ; W1 * B.50B:S
    W2 := B.54B:S ; W2 * B.60B:S
    W3 := B.64B:S ; W3 * B.70B:S
    W3 + W2 ; W3 + W1 ; W3 + W4 ; W3 =: g

So behind the loop of a set relation that is a value the registers are given out in the order W4, W1, W2, W3
(before this, ours had W2 before W1). In NHQ2 and NHQ3 the worked-out side went into W2 and the frame was flag
B.100B, count B.104B, operand B.110B: the same order as in section 1.
