#include <iostream>
#include <intrin.h>
int main()
{
	int regs[4];
	__cpuid(regs, 0x13371337);


	std::cin.get();

	return 0;
}