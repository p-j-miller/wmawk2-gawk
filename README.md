# wmawk2-gawk
Simple front end that makes gawk look like wmawk2

It provides exactly the same command line arguments as wmawk2 ( https://github.com/p-j-miller/wmawk2 ) and converts the wmawk2 extension systime(x) to the nearest gawk equivalent systime() in any supplied scripts. Using systime() means timing can only be done to a 1 second resolution (wmawk2 provides 1us resolution).
It assumes a program called gawk.exe is present on the execution path.

It was created to allow the wmawk2 tests at https://github.com/p-j-miller/wmawk2/tree/main/test to be run with gawk:
~~~
wmawk2test -d ..\..\wmawk2-gawk\wmawk2-gawk
~~~
Using the 64 bit gawk 5.4.1 from http://www.vkiefel.de/compiled-SW.html, gives:
~~~
Total test time was 4551 secs
Results:
 19 .awk files tested
  0 cases found where compiler (incorrectly) detected errors
  10 cases found differences in output from execution vs baseline
 8 .bawk files tested
  8 cases found where compiler did not detect errors that were present
  8 cases found differences in error messages vs baseline
A total of 26 errors found
~~~
The official Windows port at https://sourceforge.net/projects/ezwinports/files/ is only available in 32 bits and gives the same results (execution time was 4557 secs).

For comparison wmawk2 3v0 gives:
~~~
Total test time was 317.09 secs
Results:
 19 .awk files tested
  0 cases found where compiler (incorrectly) detected errors
  0 cases found differences in output from execution vs baseline
 8 .bawk files tested
  0 cases found where compiler did not detect errors that were present
  0 cases found differences in error messages vs baseline
All tests passed
~~~

Its designed to run on Windows, and a devc++ .dev file is provided to make it simple to build.

# Explanation of differences identified
Differences identified:
~~~
 Wmawk is much faster (317 secs vs 4551 secs for the whole test suite)

 Division by zero gives a fatal runtime error from gawk (wmawk2 gives inf or nan for 0/0)
  - logic - Wmawk2 tries hard to avoid runtime errors.
            Wmawk2 follows the rules of IEC60559 for floating point arithmetic.

 gawk print 1e100/3 gives 3333333333333333224453896013722304246165110619355184909726539264904319486405759542029132894851563520
 wmawk2 gives 3.33333e+99
	- logic - result is not an integer so should print using CONVFMT = %.6g by default, making wmawk2 correct.

Gawk print 1e-10/3 gives 3.33333e-011
Wmawk2 gives 3.33333e-11
	- logic - C standard requires a two digit exponent unless more digits are required, making wmawk2 correct.

Gawk does not check print/sprintf format parameters at compile time - only at run time.
So for "BEGIN{printf \"0x%.16x\n\"}"
Gawk gives at runtime:
gawk: cmd. line:1: fatal: not enough arguments to satisfy format string
        `0x%.16x
'
              ^ ran out for this one
Wmawk2 gives at compile time:
..\wmawk2: line 1: wrong number of arguments to printf, needs 2, has 1

  - logic - Wmawk2 tries hard to avoid runtime errors.

Gawk's bit manipulation functions give a runtime error when given -1 (in general any negative number) as a parameter
- note this is a change in behavior from gawk 3.1
Wmawk2 converts any parameter into a 32 bit integer using simple rules so cannot generate a runtime error because a
parameter is out of range
	- logic -1 is a simple way to give 0xffffffff (and more likely to be correct).
            printf "%x",-1
           prints ffffffffffffffff (even with gawk)
           Wmawk2's use of 32 bit integers is simple to understand (and matches gawk 3.1 for Windows).
           Wmawk2 tries hard to avoid runtime errors.

	Gawks latest (5v4) manual says:
		CAUTION: Beginning with gawk version 4.2, negative operands are not allowed
		for any of these functions. A negative operand produces a fatal error.
		Beginning with gawk version 5.4, if not in MPFR mode , shifting with
		lshift() or rshift() by as many or more bits than are available in the largest
		unsigned integer returns zero, instead of whatever the underlying C compiler
		might do.
		gawk attempts to treat the arguments to the bitwise functions as unsigned integers.
		For this reason, negative arguments produce a fatal error.
		In normal operation, for all of these functions, first the double-precision floating-point
		value is converted to the widest C unsigned integer type, then the bitwise operation is
		performed. If the result cannot be represented exactly as a C double, leading nonzero
		bits are removed one by one until it can be represented exactly. The result is then converted
		back into a C double.
		Gawk stores integral values in regular double-precision floating point, which only maintain 53 bits of precision.
		In short, using gawk for any but the simplest kind of bitwise operations is probably a
		bad idea; caveat emptor!

Unicode:
 gawk -f D:\AWK-library\unicode.awk -f Unicode$£€test.awk -- Dollar Pound Euro $ £ € >unicode.gout
 I tried all likely combinations of chcp 65001, gawk -b, set LC_ALL=C and none created the expected output from print/printf in all cases (these may also mask other issues).
 Some cases did change the function of strlen() etc.

 Wmawk2 does give the correct output from Unicode$£€test.awk
~~~
