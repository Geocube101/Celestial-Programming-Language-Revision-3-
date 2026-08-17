#pragma once

#include <cstdint>
#include <stack>
#include <unordered_map>
#include <vector>

#include "../Utility/StandardUtil.h"
#include "../Utility/Identifier.h"

class MyMemoryManagerThread;

/// <summary>
/// Class holding all program memory
/// </summary>
class MyMemoryManager
{
public:
	/// <summary>
	/// Class represting a smaller block of memory
	/// </summary>
	class MyMemoryBlock
	{
	private:
		MyMemoryManager* MemoryManager;
		byte* MemoryPage;
	public:
		celestial_memory_address_t BlockID;
		celestial_memory_address_t BlockOffset;
		celestial_size_t BlockSize;

		MyMemoryBlock();
		MyMemoryBlock(MyMemoryManager* manager, celestial_memory_address_t id, celestial_memory_address_t offset, celestial_size_t size, byte* page);

		bool operator== (const MyMemoryBlock& other) const;

		/// <summary>
		/// Marks this block as invalid.
		/// Any further operation on this block is an error
		/// </summary>
		void MarkInvalid();

		/// <summary>
		/// Sets a single bit at the specified position
		/// </summary>
		/// <param name="id">The bit address to set</param>
		/// <param name="value">The bit value to set</param>
		void SetBitAt(const celestial_memory_address_t id, const bool value);

		/// <summary>
		/// Sets a series of bits at the specified position from the specified buffer
		/// </summary>
		/// <param name="id">The bit address to set at</param>
		/// <param name="size">The number of bits to set</param>
		/// <param name="buffer">A buffer of bytes containing the new bit values</param>
		void SetBitsAt(const celestial_memory_address_t id, const celestial_size_t size, const byte* buffer);

		/// <summary>
		/// Sets a series of bits at the specified position from the specified buffer
		/// </summary>
		/// <param name="id">The bit address to set at</param>
		/// <param name="size">The number of bits to set</param>
		/// <param name="buffer">A buffer of bytes containing the new bit values</param>
		/// <param name="byte_size_out">The resulting number of bytes that were set</param>
		void SetBitsAt(const celestial_memory_address_t id, const celestial_size_t size, const byte* buffer, celestial_size_t& byte_size_out);

		/// <summary>
		/// Sets a series of bits at the specified position from the specified object
		/// </summary>
		/// <typeparam name="T">The typename of the object to read from</typeparam>
		/// <param name="id">The bit address to set at</param>
		/// <param name="object">The object to read bit values from</param>
		/// <param name="size">The number of bits to set</param>
		template <typename T>
		void SetBitsAs(const celestial_memory_address_t id, const T& object, const celestial_size_t size = sizeof(T) << 3)
		{
			return this->SetBitsAt(id, size, pointer_cast<const byte>(&object));
		}

		/// <summary>
		/// Sets a series of bytes at the specified position into this block
		/// </summary>
		/// <param name="id">The byte address to set at</param>
		/// <param name="buffer">The buffer to read from</param>
		/// <param name="size">The number of bytes to write</param>
		void SetBytes(const celestial_memory_address_t id, const byte* buffer, const size_t size);

		/// <summary>
		/// Gets a series of bits at the specified position from the specified buffer
		/// </summary>
		/// <param name="id">The bit address to set at</param>
		/// <param name="size">The number of bits to set</param>
		/// <param name="buffer">A buffer of bytes that will contain the new bit values</param>
		void GetBitsAt(const celestial_memory_address_t id, const celestial_size_t size, byte* buffer) const;

		/// <summary>
		/// Gets a series of bits at the specified position from the specified buffer
		/// </summary>
		/// <param name="id">The bit address to set at</param>
		/// <param name="size">The number of bits to set</param>
		/// <param name="buffer">A buffer of bytes that will contain the new bit values</param>
		/// <param name="byte_size_out">The resulting number of bytes that were set</param>
		void GetBitsAt(const celestial_memory_address_t id, const celestial_size_t size, byte* buffer, celestial_size_t& byte_size_out) const;

		/// <summary>
		/// Gets a series of bits at the specified position to the specified object
		/// </summary>
		/// <typeparam name="T">The typename of the object to write to</typeparam>
		/// <param name="id">The bit address to read at</param>
		/// <param name="object">The object to write bit values to</param>
		/// <param name="size">The number of bits to read</param>
		template <typename T>
		void GetBitsAs(const celestial_memory_address_t id, T& object, const celestial_size_t size = sizeof(T) << 3) const
		{
			this->GetBitsAt(id, size, pointer_cast<byte>(&object));
		}

		/// <summary>
		/// Gets a single specified bit
		/// </summary>
		/// <param name="id">The bit address to read</param>
		/// <returns>The bit value</returns>
		bool GetBitAt(const celestial_memory_address_t id) const;

		/// <summary>
		/// Gets whether the specified position is within this block
		/// </summary>
		/// <param name="offset">The absolute memory address</param>
		/// <returns>Whether offset is within this block</returns>
		bool ContainsOffset(celestial_memory_address_t offset) const;

		/// <returns>Whether this memory block is valid</returns>
		bool IsValid() const;

		/// <summary>
		/// Gets a series of bits at the specified position to the specified object
		/// </summary>
		/// <typeparam name="T">The typename of the object to write to</typeparam>
		/// <param name="id">The bit address to read at</param>
		/// <param name="size">The number of bits to read</param>
		/// <returns>The object</returns>
		template <typename T>
		T GetBitsAs(const celestial_memory_address_t id, const celestial_size_t size = sizeof(T) << 3) const
		{
			T object = {};
			this->GetBitsAs(id, object, size);
			return object;
		}

		/// <summary>
		/// Gets a series of bytes at the specified position as an object<br />
		/// <b>The ID must be byte aligned for proper results</b>
		/// </summary>
		/// <typeparam name="T">The typename of the object to read as</typeparam>
		/// <param name="id">The bit address to read at</param>
		/// <param name="size">The number of bytes to read</param>
		/// <returns>A reference to the specified memory as the specified object</returns>
		template <typename T>
		T& GetBytesAs(const celestial_memory_address_t id, const celestial_size_t size = sizeof(T))
		{
			if (!size) throw std::runtime_error("Invalid size");
			else if (id + size > this->BlockSize) throw std::runtime_error("Block buffer overrun");
			return *pointer_cast<T>(this->MemoryPage + id);
		}

		/// <summary>
		/// Copies bits from "src" to "dst"
		/// </summary>
		/// <param name="dst">The destination bit address</param>
		/// <param name="src">The source bit address</param>
		/// <param name="size">The number of bits to copy</param>
		void CopyBitsFromTo(const celestial_memory_address_t dst, const celestial_memory_address_t src, const celestial_size_t size);

		/// <summary>
		/// Copies bits from "src" to "dst"
		/// </summary>
		/// <param name="dst">The destination bit address</param>
		/// <param name="src">The source bit address</param>
		/// <param name="size">The number of bits to copy</param>
		/// <param name="byte_size_out">The resulting number of bytes that were coopied</param>
		void CopyBitsFromTo(const celestial_memory_address_t dst, const celestial_memory_address_t src, const celestial_size_t size, celestial_size_t& byte_size_out);

		/// <summary>
		/// Sets the specified range of bits to a single value
		/// </summary>
		/// <param name="id">The bit address to set at</param>
		/// <param name="size">The number of bits to set</param>
		/// <param name="value">The bit value to set</param>
		void FillBitsAt(const celestial_memory_address_t id, const celestial_size_t size, const bool value);

		friend std::ostream& operator<< (std::ostream& os, const MyMemoryBlock& block);
		friend std::wostream& operator<< (std::wostream& os, const MyMemoryBlock& block);
	};

	class MyStackFrame : public MyMemoryBlock
	{
	public:
		const uint16_t StackCount;
		const celestial_instruction_ptr_t ReturnAddress;
		celestial_instruction_ptr_t YieldOffset;
		MyStackFrame* Parent;

		MyStackFrame(MyMemoryManager* manager, MyStackFrame* parent, celestial_stack_id id, celestial_memory_address_t offset, celestial_size_t size, celestial_instruction_ptr_t return_address, uint16_t count);

		MyStackFrame& operator= (const MyStackFrame& src);
	};
private:
	byte* StackBuffer = nullptr;
	byte* HeapBuffer = nullptr;
	byte* CopyBuffer = nullptr;
	celestial_size_t HeapSize = 0; // The heap BlockSize (in bits)
	const celestial_size_t StackSize; // The stack BlockSize (in bytes)
	celestial_size_t CopySize = 64; // The copy buffer BlockSize (in bytes)
	std::unordered_map<celestial_identifier_t, MyMemoryBlock> HeapBlocks;
	std::unordered_map<celestial_identifier_t, celestial_size_t> FreedBlocks;
	std::vector<MyStackFrame> GlobalStackBlocks;

	/// <summary>
	/// Merges all neighboring and free heap blocks
	/// </summary>
	void MergeFreeBlocks();
public:
	/// <summary>
	/// </summary>
	/// <returns></returns>
	static uint16_t MemoryPageSize();

	/// <summary>
	/// Constructs a new memory manager
	/// </summary>
	/// <param name="stack_size_bytes">The size (in bytes) of this memory manager's stack</param>
	MyMemoryManager(celestial_size_t stack_size_bytes);
	MyMemoryManager(const MyMemoryManager&) = delete;

	/// <summary>
	/// Moves the supplied memory manager to this
	/// </summary>
	/// <param name="memory_manager">The old memory manager</param>
	MyMemoryManager(MyMemoryManager&& memory_manager) noexcept;

	/// <summary>
	/// Destroys this memory manager<br />
	/// All memory buffers are freed
	/// </summary>
	~MyMemoryManager() noexcept;

	MyMemoryManager& operator= (const MyMemoryManager&) = delete;

	/// <summary>
	/// Frees the specified heap memory
	/// </summary>
	/// <param name="id">The heap bit ID</param>
	void HeapFree(const celestial_memory_address_t id);

	/// <summary>
	/// Frees the specified heap memory block
	/// </summary>
	/// <param name="block">The memory block to free</param>
	void HeapFree(const MyMemoryBlock& block);

	/// <summary>
	/// Copies the contents of a block into the copy buffer
	/// </summary>
	/// <param name="memory_block">The block to copy from</param>
	/// <param name="offset">The block local position to begin reading</param>
	/// <param name="size">The number of bits to read</param>
	void CopyBlock(const MyMemoryBlock* memory_block, celestial_variable_id offset, celestial_size_t size);

	/// <summary>
	/// Copies the contents of the copy buffer into a block
	/// </summary>
	/// <param name="memory_block">The block to paste to</param>
	/// <param name="offset">The block local position to begin writing</param>
	/// <param name="size">The number of bits to write</param>
	void PasteBlock(MyMemoryBlock* memory_block, celestial_variable_id offset, celestial_size_t size) const;

	/// <summary>
	/// Remove a stack frame from the internal list.
	/// Should be called only by MyMemoryManagerThread
	/// </summary>
	/// <param name="frame">The frame to remove</param>
	void RemoveClosedStackFrame(const MyStackFrame* frame);

	/// <summary>
	/// Allocates a new block on the heap
	/// </summary>
	/// <param name="size">The number of bits to allocate</param>
	/// <returns>A memory block wrapping the allocated memory</returns>
	MyMemoryBlock& HeapAlloc(const celestial_size_t size);

	/// <summary>
	/// Gets a memory block by heap offset
	/// </summary>
	/// <param name="offset">The block offset</param>
	/// <returns>The memory block or nullptr if not found</returns>
	MyMemoryBlock* GetHeapBlockByOffset(const celestial_memory_address_t offset);

	/// <summary>
	/// Gets a memory block by heap offset
	/// </summary>
	/// <param name="offset">The block offset</param>
	/// <returns>The memory block or nullptr if not found</returns>
	const MyMemoryBlock* GetHeapBlockByOffset(const celestial_memory_address_t offset) const;

	/// <summary>
	/// Gets the stack frame with the same stack id and count for thread copy
	/// </summary>
	/// <param name="stack_id">The target stack ID</param>
	/// <param name="count">The target stack count</param>
	/// <returns>The matching stack or nullptr</returns>
	MyStackFrame* GetAdjacentStackFrame(celestial_stack_id stack_id, uint16_t count);

	/// <summary>
	/// Append a stack frame to the internal list.
	/// Should be called only by MyMemoryManagerThread
	/// </summary>
	/// <param name="frame">The frame to append</param>
	MyStackFrame* AppendOpenedStackFrame(MyStackFrame* parent, celestial_stack_id id, celestial_memory_address_t offset, celestial_size_t size, celestial_instruction_ptr_t return_address, uint16_t count);
};

class MyMemoryManagerThread
{
private:
	MyMemoryManager* MemoryManager;
	celestial_size_t AllocatedStackSize = 0; // The number of bits currently allocated on the stack
	std::stack<MyMemoryManager::MyStackFrame*> StackBlocks;
public:
	/// <summary>
	/// Creates a new memory manager thread forked from a parent thread
	/// </summary>
	/// <param name="parent">The parent thread</param>
	/// <returns>The child thread</returns>
	static MyMemoryManagerThread SpawnThreadFromParent(const MyMemoryManagerThread* parent);

	MyMemoryManagerThread(MyMemoryManager* memory_manager);

	/// <summary>
	/// Pops a stack frame off the stack, moving the instruction pointer to the specified return address
	/// </summary>
	/// <param name="instruction_ptr_out">The instruction pointer to update</param>
	void PopStackFrame(celestial_instruction_ptr_t& instruction_ptr_out);

	/// <summary>
	/// Frees the specified heap memory
	/// </summary>
	/// <param name="id">The heap bit ID</param>
	void HeapFree(const celestial_memory_address_t id);

	/// <summary>
	/// Frees the specified heap memory block
	/// </summary>
	/// <param name="block">The memory block to free</param>
	void HeapFree(const MyMemoryManager::MyMemoryBlock& block);

	/// <summary>
	/// Copies the contents of a block into the copy buffer
	/// </summary>
	/// <param name="memory_block">The block to copy from</param>
	/// <param name="offset">The block local position to begin reading</param>
	/// <param name="size">The number of bits to read</param>
	void CopyBlock(const MyMemoryManager::MyMemoryBlock* memory_block, celestial_variable_id offset, celestial_size_t size);

	/// <summary>
	/// Copies the contents of the copy buffer into a block
	/// </summary>
	/// <param name="memory_block">The block to paste to</param>
	/// <param name="offset">The block local position to begin writing</param>
	/// <param name="size">The number of bits to write</param>
	void PasteBlock(MyMemoryManager::MyMemoryBlock* memory_block, celestial_variable_id offset, celestial_size_t size) const;

	/// <summary>
	/// Appends a new stack frame onto the stack
	/// </summary>
	/// <param name="stack_id">The stack frame ID</param>
	/// <param name="size">The stack frame size in bits</param>
	/// <param name="return_address">The instruction pointer to return to</param>
	/// <returns>A stack frame wrapping the memory</returns>
	MyMemoryManager::MyStackFrame* AppendStackFrame(const celestial_stack_id stack_id, const celestial_size_t size, celestial_instruction_ptr_t return_address);

	/// <summary>
	/// Gets the current stack frame
	/// </summary>
	/// <returns>Frame at top of stack</returns>
	MyMemoryManager::MyStackFrame* GetCurrentStackFrame();

	/// <summary>
	/// Gets the current stack frame
	/// </summary>
	/// <returns>Frame at top of stack</returns>
	const MyMemoryManager::MyStackFrame* GetCurrentStackFrame() const;

	/// <summary>
	/// Gets a stack frame by ID
	/// </summary>
	/// <returns>Frame on stack with ID or nullptr</returns>
	MyMemoryManager::MyStackFrame* GetStackFrameByID(celestial_stack_id stack_id);

	/// <summary>
	/// Gets a stack frame by ID
	/// </summary>
	/// <returns>Frame on stack with ID or nullptr</returns>
	const MyMemoryManager::MyStackFrame* GetStackFrameByID(celestial_stack_id stack_id) const;

	/// <summary>
	/// Allocates a new block on the heap
	/// </summary>
	/// <param name="size">The number of bits to allocate</param>
	/// <returns>A memory block wrapping the allocated memory</returns>
	MyMemoryManager::MyMemoryBlock& HeapAlloc(const celestial_size_t size);

	/// <summary>
	/// Gets a memory block by memory address
	/// </summary>
	/// <param name="address">The block ID and offset</param>
	/// <returns>The memory block or nullptr if not found</returns>
	MyMemoryManager::MyMemoryBlock* GetTargetMemoryBlock(const CelestialIdentifier& address);

	/// <summary>
	/// Gets a memory block by memory address
	/// </summary>
	/// <param name="address">The block ID and offset</param>
	/// <returns>The memory block or nullptr if not found</returns>
	const MyMemoryManager::MyMemoryBlock* GetTargetMemoryBlock(const CelestialIdentifier& address) const;
};
