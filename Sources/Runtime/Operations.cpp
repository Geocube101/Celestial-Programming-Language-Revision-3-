#include "../../Headers/Runtime/Operations.h"


/* MyOperand */
MyOperand::MyOperand() {}
MyOperand::MyOperand(MyMemoryManager* memory_manager) : MyMemoryManager::MyMemoryBlock(memory_manager, 0, 0, CELESTIAL_MAX_INTEGRAL_SIZE << 3, this->Buffer) {}

/* MyOperandStack */
MyOperandStack::MyOperandStack(MyMemoryManager* memory_manager, size_t capacity) : Count(0), MemoryManager(memory_manager), Capacity(capacity)
{
	if (capacity == 0) return;
	this->OperandStack = new MyOperand[capacity];
}
MyOperandStack::~MyOperandStack() noexcept
{
	if (this->OperandStack == nullptr) return;
	delete[] this->OperandStack;
	this->OperandStack = nullptr;
}

void MyOperandStack::pop()
{
	--this->Count;
}

size_t MyOperandStack::size() const
{
	return this->Count;
}

MyOperand& MyOperandStack::top()
{
	return this->OperandStack[this->Count - 1];
}
const MyOperand& MyOperandStack::top() const
{
	return this->OperandStack[this->Count - 1];
}

MyOperand& MyOperandStack::push()
{
	if (this->Count >= this->Capacity)
	{
		MyOperand* old_array = this->OperandStack;
		this->OperandStack = new MyOperand[this->Capacity << 1];
		for (size_t i = 0; i < this->Capacity; ++i) this->OperandStack[i] = old_array[i];
		this->Capacity <<= 1;
		delete[] old_array;
	}

	this->OperandStack[this->Count] = { this->MemoryManager };
	++this->Count;
	return this->top();
}