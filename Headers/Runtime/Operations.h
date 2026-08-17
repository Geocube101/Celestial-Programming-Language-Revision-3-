#pragma once

#include "MemoryManager.h"

struct MyOperand : public MyMemoryManager::MyMemoryBlock
{
	byte Buffer[CELESTIAL_MAX_INTEGRAL_SIZE];

	MyOperand();
	MyOperand(MyMemoryManager* memory_manager);
};

class MyOperandStack
{
private:
	size_t Count = 0;
	size_t Capacity = 0;
	MyOperand* OperandStack = nullptr;
	MyMemoryManager* MemoryManager;
public:
	MyOperandStack(MyMemoryManager* memory_manager, size_t capacity);
	~MyOperandStack() noexcept;

	void pop();
	
	size_t size() const;

	MyOperand& top();
	const MyOperand& top() const;

	MyOperand& push();
};