#include "../../Headers/Runtime/MemoryManager.h"

#include <chrono>
#include <vector>
#include <format>
#include <string>

#include "../../Headers/Runtime/Exceptions.h"

/* MyMemoryBlock */
MyMemoryManager::MyMemoryBlock::MyMemoryBlock() : MemoryManager(nullptr), BlockID(0), BlockOffset(0), BlockSize(0), MemoryPage(nullptr) {}
MyMemoryManager::MyMemoryBlock::MyMemoryBlock(MyMemoryManager* manager, celestial_memory_address_t id, celestial_memory_address_t offset, celestial_size_t size, byte* page) : MemoryManager(manager), BlockID(id), BlockOffset(offset), BlockSize(size), MemoryPage(page + offset) {}

bool MyMemoryManager::MyMemoryBlock::operator== (const MyMemoryBlock& other) const
{
	return this->BlockID == other.BlockID && this->BlockOffset == other.BlockOffset && this->BlockSize == other.BlockSize && this->MemoryPage == this->MemoryPage;
}

void MyMemoryManager::MyMemoryBlock::MarkInvalid()
{
	this->MemoryPage = nullptr;
	this->MemoryManager = nullptr;
}

void MyMemoryManager::MyMemoryBlock::SetBitAt(const celestial_memory_address_t id, const bool value)
{
	size_t byte_pos = (static_cast<uint_fast64_t>(id) >> 3);
	byte bit_pos = id & 0b111;
	this->MemoryPage[byte_pos] = (this->MemoryPage[byte_pos] & ~(1 << bit_pos)) | (static_cast<byte>(value) << bit_pos);
}
void MyMemoryManager::MyMemoryBlock::SetBitsAt(const celestial_memory_address_t id, const celestial_size_t size, const byte* buffer)
{
	if (!size) return;
	else if (id + size > this->BlockSize) throw std::runtime_error("Block buffer overrun");
	byte* page = this->MemoryPage;
	size_t byte_cursor = (static_cast<uint_fast64_t>(id) >> 3);
	byte bit_cursor = size & 0b111;
	size_t byte_size = (size >> 3) + (bit_cursor != 0);
	
	if (page == nullptr) throw InvalidPointerError(this->BlockID, id);
	else if (bit_cursor == 0 && (size & 0b111) == 0) memcpy(page + byte_cursor, buffer, byte_size);
	else
	{
		const byte inv_bit_cursor = 8U - bit_cursor;
		byte mask = 0xFF;
		byte inv_mask = ~mask;
		byte carry = 0x00;
		uint8_t remaining = 0;
		size_t index = 0;
		size_t curr, end;

		for (curr = byte_cursor + bit_cursor, end = curr + size; curr < end; curr += 8U, ++index, ++byte_cursor)
		{
			remaining = static_cast<uint8_t>(min(inv_bit_cursor, end - curr));
			mask = ((0xFF >> bit_cursor) | inv_mask) & (0xFF << (inv_bit_cursor - remaining));
			inv_mask = ~mask;
			//printf("MASK=%02X ~MASK=%02X REM=%u BIT=%llu REMOFF=%llu\n", mask, inv_mask, remaining, bit_cursor, (8U - bit_cursor - ((BlockSize % (8U - bit_cursor)))));
			byte value = ((buffer[index] >> bit_cursor) & mask) | carry;
			carry = buffer[index] << inv_bit_cursor;
			page[byte_cursor] = (page[byte_cursor] & inv_mask) | value;
		}

		if (curr <= end)
		{
			remaining = static_cast<uint8_t>(end - curr + bit_cursor);
			mask = 0xFF << (8U - remaining);
			inv_mask = ~mask;
			page[byte_cursor] = (page[byte_cursor] & inv_mask) | (carry & mask);
		}
	}

	//for (size_t i = 0; i < this->HeapSize; ++i) printf("%02X ", this->HeapBuffer[i]);
	//printf("\n");
}
void MyMemoryManager::MyMemoryBlock::SetBitsAt(const celestial_memory_address_t id, const celestial_size_t size, const byte* buffer, celestial_size_t& byte_size_out)
{
	if (!size) return;
	else if (id + size > this->BlockSize) throw std::runtime_error("Block buffer overrun");
	byte* page = this->MemoryPage;
	size_t byte_cursor = (static_cast<uint_fast64_t>(id) >> 3);
	byte bit_cursor = size & 0b111;
	byte_size_out = (size >> 3) + (bit_cursor != 0);

	if (page == nullptr) throw InvalidPointerError(this->BlockID, id);
	else if (bit_cursor == 0 && (size & 0b111) == 0) memcpy(page + byte_cursor, buffer, byte_size_out);
	else
	{
		const byte inv_bit_cursor = 8U - bit_cursor;
		byte mask = 0xFF;
		byte inv_mask = ~mask;
		byte carry = 0x00;
		uint8_t remaining = 0;
		size_t index = 0;
		size_t curr, end;

		for (curr = byte_cursor + bit_cursor, end = curr + size; curr < end; curr += 8U, ++index, ++byte_cursor)
		{
			remaining = static_cast<uint8_t>(min(inv_bit_cursor, end - curr));
			mask = ((0xFF >> bit_cursor) | inv_mask) & (0xFF << (inv_bit_cursor - remaining));
			inv_mask = ~mask;
			//printf("MASK=%02X ~MASK=%02X REM=%u BIT=%llu REMOFF=%llu\n", mask, inv_mask, remaining, bit_cursor, (8U - bit_cursor - ((BlockSize % (8U - bit_cursor)))));
			byte value = ((buffer[index] >> bit_cursor) & mask) | carry;
			carry = buffer[index] << inv_bit_cursor;
			page[byte_cursor] = (page[byte_cursor] & inv_mask) | value;
		}

		if (curr <= end)
		{
			remaining = static_cast<uint8_t>(end - curr + bit_cursor);
			mask = 0xFF << (8U - remaining);
			inv_mask = ~mask;
			page[byte_cursor] = (page[byte_cursor] & inv_mask) | (carry & mask);
		}
	}

	//for (size_t i = 0; i < this->HeapSize; ++i) printf("%02X ", this->HeapBuffer[i]);
	//printf("\n");
}
void MyMemoryManager::MyMemoryBlock::SetBytes(const celestial_memory_address_t id, const byte* buffer, const size_t size)
{
	if (!size) return;
	else if (id + size > (this->BlockSize >> 3)) throw std::runtime_error("Block buffer overrun");
	memcpy(this->MemoryPage + id, buffer, size);
}
void MyMemoryManager::MyMemoryBlock::GetBitsAt(const celestial_memory_address_t id, const celestial_size_t size, byte* buffer) const
{
	if (!size) return;
	else if (id + size > this->BlockSize) throw std::runtime_error("Block buffer overrun");
	const byte* page = this->MemoryPage;
	size_t byte_cursor = (static_cast<uint_fast64_t>(id) >> 3);
	byte bit_cursor = size & 0b111;
	size_t byte_size = (size >> 3) + (bit_cursor != 0);

	if (page == nullptr) throw InvalidPointerError(this->BlockID, id);
	else if (bit_cursor == 0 && (size & 0b111) == 0) memcpy(buffer, page + byte_cursor, byte_size);
	else
	{
		uint_fast8_t remaining;
		fast_byte carry = '\x00';
		fast_byte bit_mask = '\xFF';
		uint_fast64_t index = 0;
		celestial_size_t curr, end;

		for (curr = byte_cursor + bit_cursor, end = curr + size; curr < end; curr += 8U, ++index)
		{
			remaining = static_cast<uint_fast8_t>('\x08' - min('\x08', end - curr + bit_cursor));
			bit_mask = (static_cast<byte>('\xFF') >> (bit_cursor * !index)) & (static_cast<byte>('\xFF') << remaining);
			carry = page[byte_cursor + index + 1U] >> ('\x08' - bit_cursor);
			const fast_byte value = ((page[byte_cursor + index] & bit_mask) << bit_cursor) | carry;
			buffer[index] = value;
		}
	}
}
void MyMemoryManager::MyMemoryBlock::GetBitsAt(const celestial_memory_address_t id, const celestial_size_t size, byte* buffer, celestial_size_t& byte_size_out) const
{
	if (!size) return;
	else if (id + size > this->BlockSize) throw std::runtime_error("Block buffer overrun");
	const byte* page = this->MemoryPage;
	size_t byte_cursor = (static_cast<uint_fast64_t>(id) >> 3);
	byte bit_cursor = size & 0b111;
	byte_size_out = (size >> 3) + (bit_cursor != 0);

	if (page == nullptr) throw InvalidPointerError(this->BlockID, id);
	else if (bit_cursor == 0 && (size & 0b111) == 0) memcpy(buffer, page + byte_cursor, byte_size_out);
	else
	{
		uint_fast8_t remaining;
		fast_byte carry = '\x00';
		fast_byte bit_mask = '\xFF';
		uint_fast64_t index = 0;
		celestial_size_t curr, end;

		for (curr = byte_cursor + bit_cursor, end = curr + size; curr < end; curr += 8U, ++index)
		{
			remaining = static_cast<uint_fast8_t>('\x08' - min('\x08', end - curr + bit_cursor));
			bit_mask = (static_cast<byte>('\xFF') >> (bit_cursor * !index)) & (static_cast<byte>('\xFF') << remaining);
			carry = page[byte_cursor + index + 1U] >> ('\x08' - bit_cursor);
			const fast_byte value = ((page[byte_cursor + index] & bit_mask) << bit_cursor) | carry;
			buffer[index] = value;
		}
	}
}
void MyMemoryManager::MyMemoryBlock::CopyBitsFromTo(const celestial_memory_address_t dst, const celestial_memory_address_t src, const celestial_size_t size)
{
	celestial_size_t byte_size = (size >> 3) + ((size & 0b111) != 0);

	if (this->MemoryManager->CopySize < byte_size)
	{
		void* ptr = realloc(this->MemoryManager->CopyBuffer, byte_size);
		if (ptr == nullptr) throw std::bad_alloc();
		this->MemoryManager->CopyBuffer = static_cast<byte*>(ptr);
		this->MemoryManager->CopySize = byte_size;
	}

	this->GetBitsAt(src, size, this->MemoryManager->CopyBuffer);
	this->SetBitsAt(dst, size, this->MemoryManager->CopyBuffer);
}
void MyMemoryManager::MyMemoryBlock::CopyBitsFromTo(const celestial_memory_address_t dst, const celestial_memory_address_t src, const celestial_size_t size, celestial_size_t& byte_size_out)
{
	celestial_size_t byte_size = (size >> 3) + ((size & 0b111) != 0);

	if (this->MemoryManager->CopySize < byte_size)
	{
		void* ptr = realloc(this->MemoryManager->CopyBuffer, byte_size);
		if (ptr == nullptr) throw std::bad_alloc();
		this->MemoryManager->CopyBuffer = static_cast<byte*>(ptr);
		this->MemoryManager->CopySize = byte_size;
	}

	this->GetBitsAt(src, size, this->MemoryManager->CopyBuffer, byte_size_out);
	this->SetBitsAt(dst, size, this->MemoryManager->CopyBuffer, byte_size_out);
}
void MyMemoryManager::MyMemoryBlock::FillBitsAt(const celestial_memory_address_t id, const celestial_size_t size, const bool value)
{

}

bool MyMemoryManager::MyMemoryBlock::GetBitAt(const celestial_memory_address_t id) const
{
	const byte* page = this->MemoryPage;
	size_t byte_cursor = (static_cast<uint_fast64_t>(id) >> 3) + 1;
	byte bit_cursor = 1 & 0b111;
	size_t byte_size = (1 >> 3) + (bit_cursor != 0);
	if (page == nullptr) throw InvalidPointerError(this->BlockID, id);
	return static_cast<bool>((page[byte_cursor] >> (bit_cursor)) & 0b1);
}

bool MyMemoryManager::MyMemoryBlock::ContainsOffset(celestial_memory_address_t offset) const
{
	return offset >= this->BlockOffset && offset < this->BlockOffset + this->BlockSize;
}

bool MyMemoryManager::MyMemoryBlock::IsValid() const
{
	return this->BlockSize > 0 && this->MemoryPage != nullptr && this->MemoryManager != nullptr;
}

std::ostream& operator<< (std::ostream& os, const MyMemoryManager::MyMemoryBlock& block)
{
	os << std::format("<MemoryBlock ID={:d} ({:d} bits) @ 0x{:X}>", block.BlockID, block.BlockSize, reinterpret_cast<uintptr_t>(&block));
	return os;
}
std::wostream& operator<< (std::wostream& os, const MyMemoryManager::MyMemoryBlock& block)
{
	os << std::format(L"<MemoryBlock ID={:d} ({:d} bits) @ 0x{:X}>", block.BlockID, block.BlockSize, reinterpret_cast<uintptr_t>(&block));
	return os;
}

/* MyStackFrame */
MyMemoryManager::MyStackFrame::MyStackFrame(MyMemoryManager* manager, MyStackFrame* parent, celestial_stack_id id, celestial_memory_address_t offset, celestial_size_t size, celestial_instruction_ptr_t return_address, uint16_t count) : MyMemoryBlock(manager, id, offset, size, manager->StackBuffer), Parent(parent), ReturnAddress(return_address), YieldOffset(0), StackCount(count)
{
	
}

MyMemoryManager::MyStackFrame& MyMemoryManager::MyStackFrame::operator= (const MyStackFrame& src)
{
	throw std::runtime_error("You shouldn't be here");
}

/* MyMemoryManager */
#ifdef _WIN32
#include <Windows.h>

uint16_t MyMemoryManager::MemoryPageSize()
{
	SYSTEM_INFO sysInfo;
	GetSystemInfo(&sysInfo);
	return static_cast<uint16_t>(sysInfo.dwPageSize);
}

#else
#include <unistd.h>

uint16_t MyMemoryManager::MemoryPageSize()
{
	return static_cast<uint16_t>(sysconf(_SC_PAGESIZE));
}

#endif

MyMemoryManager::MyMemoryManager(celestial_size_t stack_size_bytes) : StackSize(stack_size_bytes)
{
	uint16_t page_size = MyMemoryManager::MemoryPageSize();
	uint64_t page_count = stack_size_bytes / page_size + (stack_size_bytes % page_size != 0);
	void* stack_buffer = calloc(page_count * page_size, 1U);
	if (stack_buffer == nullptr) throw std::bad_alloc();
	this->StackBuffer = static_cast<byte*>(stack_buffer);
	this->CopyBuffer = static_cast<byte*>(malloc(this->CopySize));
	if (this->CopyBuffer == nullptr) throw std::bad_alloc();
}
MyMemoryManager::MyMemoryManager(MyMemoryManager&& memory_manager) noexcept : StackSize(memory_manager.StackSize), StackBuffer(memory_manager.StackBuffer), HeapSize(memory_manager.HeapSize), HeapBuffer(memory_manager.HeapBuffer), CopySize(memory_manager.CopySize), CopyBuffer(memory_manager.CopyBuffer)
{
	memory_manager.StackBuffer = nullptr;
	memory_manager.HeapBuffer = nullptr;
	memory_manager.CopyBuffer = nullptr;
}
MyMemoryManager::~MyMemoryManager() noexcept
{
	free(this->StackBuffer);
	free(this->HeapBuffer);
	free(this->CopyBuffer);
	this->StackBuffer = nullptr;
	this->HeapBuffer = nullptr;
	this->CopyBuffer = nullptr;
}

void MyMemoryManager::HeapFree(const celestial_memory_address_t id)
{
	if (!this->HeapBlocks.contains(id)) return;
	celestial_size_t size = this->HeapBlocks.at(id).BlockSize;
	this->HeapBlocks.erase(id);
	this->FreedBlocks.emplace(id, size);
}
void MyMemoryManager::HeapFree(const MyMemoryBlock& block)
{
	return this->HeapFree(block.BlockID);
}
void MyMemoryManager::MergeFreeBlocks()
{
	std::vector<celestial_memory_address_t> closed(this->FreedBlocks.size());

	for (std::unordered_map<celestial_memory_address_t, celestial_size_t>::iterator iter = this->FreedBlocks.begin(); iter != this->FreedBlocks.end(); ++iter)
	{
		auto& [id, size] = *iter;
		auto& [next_id, next_size] = *std::next(iter);

		if (id + size == next_id)
		{
			closed.push_back(next_id);
			this->FreedBlocks.at(id) = size + next_size;
			--iter;
		}
	}

	for (celestial_memory_address_t id : closed) this->FreedBlocks.erase(id);
}

void MyMemoryManager::CopyBlock(const MyMemoryBlock* memory_block, celestial_variable_id offset, celestial_size_t size)
{
	memory_block->GetBitsAt(offset, size, this->CopyBuffer);
}
void MyMemoryManager::PasteBlock(MyMemoryBlock* memory_block, celestial_variable_id offset, celestial_size_t size) const
{
	memory_block->SetBitsAt(offset, size, this->CopyBuffer);
}

void MyMemoryManager::RemoveClosedStackFrame(const MyStackFrame* frame)
{
	std::vector<MyStackFrame>::iterator&& iter = this->GlobalStackBlocks.begin();
	const std::vector<MyStackFrame>::iterator& end = this->GlobalStackBlocks.end();

	for (iter; iter != end; ++iter)
	{
		if (*iter == *frame)
		{
			this->GlobalStackBlocks.erase(iter, iter + 1);
			return;
		}
	}
}

MyMemoryManager::MyMemoryBlock& MyMemoryManager::HeapAlloc(const celestial_size_t size)
{
	if (size == 0) throw std::runtime_error("Allocating empty block");
	this->MergeFreeBlocks();

	for (auto& [block_id, block_size] : this->FreedBlocks)
	{
		if (size <= block_size)
		{
			if (size < block_size) this->FreedBlocks.emplace(block_id + size, block_size - size);
			this->FreedBlocks.erase(block_id);
			return (*this->HeapBlocks.emplace(block_id, MyMemoryBlock(this, block_id, block_id, size, this->HeapBuffer)).first).second;
		}
	}

	celestial_size_t byte_size = (size >> 3) + ((size & 0b111) != 0);
	celestial_size_t remaining = byte_size - size;
	void* heap = realloc(this->HeapBuffer, byte_size);
	if (heap == nullptr) throw std::bad_alloc();
	this->HeapBuffer = static_cast<byte*>(heap);
	MyMemoryBlock& block = (*this->HeapBlocks.emplace(this->HeapSize, MyMemoryBlock(this, this->HeapSize, -(this->HeapSize + 1U), size, this->HeapBuffer)).first).second;
	this->HeapSize += size;
	return block;
}

MyMemoryManager::MyMemoryBlock* MyMemoryManager::GetHeapBlockByOffset(const celestial_memory_address_t offset)
{
	for (auto& [block_id, block] : this->HeapBlocks) if (block.ContainsOffset(offset)) return &block;
	return nullptr;
}

const MyMemoryManager::MyMemoryBlock* MyMemoryManager::GetHeapBlockByOffset(const celestial_memory_address_t offset) const
{
	for (const auto& [block_id, block] : this->HeapBlocks) if (block.ContainsOffset(offset)) return &block;
	return nullptr;
}

MyMemoryManager::MyStackFrame* MyMemoryManager::GetAdjacentStackFrame(celestial_stack_id stack_id, uint16_t count)
{
	std::vector<MyStackFrame>::reverse_iterator&& iter = this->GlobalStackBlocks.rbegin();
	const std::vector<MyStackFrame>::reverse_iterator& end = this->GlobalStackBlocks.rend();

	for (iter; iter != end; ++iter)
	{
		MyStackFrame& frame = *iter;
		if (frame.BlockID == stack_id && frame.StackCount == count) return &frame;
	}

	return nullptr;
}

MyMemoryManager::MyStackFrame* MyMemoryManager::AppendOpenedStackFrame(MyStackFrame* parent, celestial_stack_id id, celestial_memory_address_t offset, celestial_size_t size, celestial_instruction_ptr_t return_address, uint16_t count)
{
	return &this->GlobalStackBlocks.emplace_back(this, parent, id, offset, size, return_address, count);
}

/* MyMemoryManagerThread */
MyMemoryManagerThread MyMemoryManagerThread::SpawnThreadFromParent(const MyMemoryManagerThread* parent)
{
	MyMemoryManagerThread thread(parent->MemoryManager);
	thread.AllocatedStackSize = parent->AllocatedStackSize;
	thread.StackBlocks = parent->StackBlocks;
	return thread;
}

MyMemoryManagerThread::MyMemoryManagerThread(MyMemoryManager* memory_manager) : MemoryManager(memory_manager) {}

void MyMemoryManagerThread::HeapFree(const celestial_memory_address_t id)
{
	return this->MemoryManager->HeapFree(id);
}
void MyMemoryManagerThread::HeapFree(const MyMemoryManager::MyMemoryBlock& block)
{
	return this->MemoryManager->HeapFree(block);
}

void MyMemoryManagerThread::PopStackFrame(celestial_instruction_ptr_t& instruction_ptr_out)
{
	MyMemoryManager::MyStackFrame* top = this->StackBlocks.top();
	instruction_ptr_out = top->ReturnAddress;
	this->MemoryManager->RemoveClosedStackFrame(top);
	this->AllocatedStackSize -= top->BlockSize;
	this->StackBlocks.pop();
}

void MyMemoryManagerThread::CopyBlock(const MyMemoryManager::MyMemoryBlock* memory_block, celestial_variable_id offset, celestial_size_t size)
{
	return this->MemoryManager->CopyBlock(memory_block, offset, size);
}
void MyMemoryManagerThread::PasteBlock(MyMemoryManager::MyMemoryBlock* memory_block, celestial_variable_id offset, celestial_size_t size) const
{
	return this->MemoryManager->PasteBlock(memory_block, offset, size);
}

MyMemoryManager::MyStackFrame* MyMemoryManagerThread::AppendStackFrame(celestial_stack_id stack_id, const celestial_size_t size, celestial_instruction_ptr_t return_address)
{
	bool empty = this->StackBlocks.empty();
	MyMemoryManager::MyStackFrame* parent = (empty) ? nullptr : this->StackBlocks.top();
	MyMemoryManager::MyStackFrame* last = (empty) ? nullptr : this->GetStackFrameByID(stack_id);
	MyMemoryManager::MyStackFrame* frame = this->MemoryManager->GetAdjacentStackFrame(stack_id, (last == nullptr) ? 0 : last->StackCount);

	if (frame == nullptr)
	{
		frame = this->MemoryManager->AppendOpenedStackFrame(parent, stack_id, this->AllocatedStackSize, size, return_address, 1);
		this->StackBlocks.push(frame);
		this->AllocatedStackSize += size;
	}
	else
	{
		if (frame->BlockSize != size) throw std::runtime_error("Size mismatch for same stack ID");
		frame = this->MemoryManager->AppendOpenedStackFrame(parent, stack_id, frame->BlockOffset, size, return_address, 1);
		this->AllocatedStackSize += frame->BlockSize;
	}
	
	return frame;
}

MyMemoryManager::MyStackFrame* MyMemoryManagerThread::GetCurrentStackFrame()
{
	return this->StackBlocks.top();
}

const MyMemoryManager::MyStackFrame* MyMemoryManagerThread::GetCurrentStackFrame() const
{
	return this->StackBlocks.top();
}

MyMemoryManager::MyStackFrame* MyMemoryManagerThread::GetStackFrameByID(celestial_stack_id stack_id)
{
	//if (this->StackBlocks.empty()) return nullptr;
	MyMemoryManager::MyStackFrame* frame = this->StackBlocks.top();
	
	while (frame != nullptr)
	{
		if (frame->BlockID == stack_id) return frame;
		frame = frame->Parent;
	}

	return nullptr;
}

const MyMemoryManager::MyStackFrame* MyMemoryManagerThread::GetStackFrameByID(celestial_stack_id stack_id) const
{
	const MyMemoryManager::MyStackFrame* frame = this->StackBlocks.top();

	while (frame != nullptr)
	{
		if (frame->BlockID == stack_id) return frame;
		frame = frame->Parent;
	}

	return nullptr;
}

MyMemoryManager::MyMemoryBlock& MyMemoryManagerThread::HeapAlloc(const celestial_size_t size)
{
	return this->MemoryManager->HeapAlloc(size);
}

MyMemoryManager::MyMemoryBlock* MyMemoryManagerThread::GetTargetMemoryBlock(const CelestialIdentifier& address)
{
	const celestial_identifier_t full_address = address;
	if ((full_address & 0x8000000000000000) != 0) return this->MemoryManager->GetHeapBlockByOffset(full_address);
	else return this->GetStackFrameByID(full_address >> 32);
}

const MyMemoryManager::MyMemoryBlock* MyMemoryManagerThread::GetTargetMemoryBlock(const CelestialIdentifier& address) const
{
	const celestial_identifier_t full_address = address;
	if ((full_address & 0x8000000000000000) != 0) return this->MemoryManager->GetHeapBlockByOffset(full_address);
	else return this->GetStackFrameByID(full_address >> 32);
}