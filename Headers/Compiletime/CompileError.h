#pragma once

#include <iostream>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

//#include "Objects/Functions.h"
class MyFunctionSignature;

class MyErrorTraceback
{
public:
	class TracebackLevel
	{
	private:
		size_t LineNumber;
		size_t CharacterOffset;
		std::filesystem::path FileName;
		std::wstring ProgramLine;
		MyFunctionSignature* CallerSig;
	public:
		friend class MyErrorTraceback;

		TracebackLevel(size_t line_number, size_t char_pos, const std::filesystem::path& file_name, const std::wstring& program_line);
		TracebackLevel(size_t line_number, size_t char_pos, const std::filesystem::path& file_name, const std::wstring& program_line, const MyFunctionSignature& caller_signature);
		TracebackLevel(const TracebackLevel& other);
		TracebackLevel(TracebackLevel&& other) noexcept;
		~TracebackLevel() noexcept;

		TracebackLevel& operator= (const TracebackLevel& other);

		size_t GetLineNumber() const;
		size_t GetCharacterPos() const;
		const std::filesystem::path& GetFileName() const;
		const std::wstring& GetProgramLine() const;
		std::optional<MyFunctionSignature> GetCallerSignature() const;
	};
private:
	std::vector<TracebackLevel> TracebackLevels;
public:
	class iterator
	{
	private:
		size_t Index;
		MyErrorTraceback& Traceback;
		iterator(MyErrorTraceback& tb, size_t index);
	public:
		bool operator== (const iterator& other) const;

		iterator operator++(int);
		iterator& operator++();

		iterator operator--(int);
		iterator& operator--();

		iterator operator+(int64_t offset);
		iterator operator-(int64_t offset);

		TracebackLevel& operator* () const;
		TracebackLevel* operator-> () const;

		friend class MyErrorTraceback;
	};

	class const_iterator
	{
	private:
		size_t Index;
		const MyErrorTraceback& Traceback;
		const_iterator(const MyErrorTraceback& tb, size_t index);
	public:
		bool operator== (const const_iterator& other) const;

		const_iterator operator++(int);
		const_iterator& operator++();

		const_iterator operator--(int);
		const_iterator& operator--();

		const_iterator operator+(int64_t offset);
		const_iterator operator-(int64_t offset);

		const TracebackLevel& operator* () const;
		const TracebackLevel* operator-> () const;

		friend class MyErrorTraceback;
	};

	MyErrorTraceback& Append(const MyErrorTraceback::TracebackLevel& trace);
	MyErrorTraceback& Append(const std::wstring& file_name, const std::wstring& line, size_t line_number, size_t char_pos);
	MyErrorTraceback& Append(const std::wstring& file_name, const std::wstring& line, size_t line_number, size_t char_pos, const MyFunctionSignature& caller_signature);

	MyErrorTraceback& Insert(size_t index, const MyErrorTraceback::TracebackLevel& trace);
	MyErrorTraceback& Insert(size_t index, const std::wstring& file_name, const std::wstring& line, size_t line_number, size_t char_pos);
	MyErrorTraceback& Insert(size_t index, const std::wstring& file_name, const std::wstring& line, size_t line_number, size_t char_pos, const MyFunctionSignature& caller_signature);

	iterator begin();
	iterator end();

	const_iterator begin() const;
	const_iterator end() const;
};

class MyCompileErrorType
{
private:
	MyCompileErrorType(const std::wstring& error_name, int error_code = 1, bool catchable = true, const std::vector<MyCompileErrorType>& supers = {});
	MyCompileErrorType(const std::wstring& error_name, const std::vector<MyCompileErrorType>& supers);

	void GetParentStack(std::vector<const MyCompileErrorType*>& parents) const;
public:
	const bool Catchable;
	const int ErrorCode;
	const std::wstring ErrorName;
	const std::vector<MyCompileErrorType> Supers;

	static const MyCompileErrorType& UncatchableErrorType();
	static const MyCompileErrorType& CatchableErrorType();

	static const MyCompileErrorType& RuntimeException();
	static const MyCompileErrorType& RuntimeError();

	static const MyCompileErrorType& ManualInterruptException();

	// IO Exceptions
	static const MyCompileErrorType& IOException();
	static const MyCompileErrorType& FileNotFoundException();
	static const MyCompileErrorType& FileExistsException();
	static const MyCompileErrorType& NotAFileException();
	static const MyCompileErrorType& NotADirectoryException();
	static const MyCompileErrorType& EOFException();
	static const MyCompileErrorType& BrokenPipeException();
	static const MyCompileErrorType& ConnectionAbortedException();
	static const MyCompileErrorType& ConnectionRefusedException();
	static const MyCompileErrorType& ConnectionResetException();
	static const MyCompileErrorType& ConnectionTimedOutException();

	static const MyCompileErrorType& ValueException();
	static const MyCompileErrorType& TypeException();
	static const MyCompileErrorType& ArithmeticException();
	static const MyCompileErrorType& IndexOutOfBoundsException();
	static const MyCompileErrorType& KeyNotFoundException();
	static const MyCompileErrorType& NullPointerException();
	static const MyCompileErrorType& NullReferenceException();
	static const MyCompileErrorType& AssertionException();
	static const MyCompileErrorType& AttributeException();
	static const MyCompileErrorType& ImportException();
	static const MyCompileErrorType& NotImplementedException();

	static const MyCompileErrorType& OSError();
	static const MyCompileErrorType& OSException();
	static const MyCompileErrorType& AccessException();

	static const MyCompileErrorType& SystemExitError();

	// Memory Errors
	static const MyCompileErrorType& MemoryError();
	static const MyCompileErrorType& MemoryAccessError();
	static const MyCompileErrorType& StackOverflowError();
	static const MyCompileErrorType& MemoryCollisionError();

	// Compiler Errors
	static const MyCompileErrorType& Success();
	static const MyCompileErrorType& CompilerError();
	static const MyCompileErrorType& SyntaxError();
	static const MyCompileErrorType& CompilerImportError();
	static const MyCompileErrorType& ObjectNotFoundError();
	static const MyCompileErrorType& ObjectRedeclaredError();
	static const MyCompileErrorType& ConstModificationError();
	static const MyCompileErrorType& TypeCastError();
	static const MyCompileErrorType& CorruptError();
	static const MyCompileErrorType& TypeQualificationError();
	static const MyCompileErrorType& ArgumentError();
	static const MyCompileErrorType& ArgumentOverflowError();
	static const MyCompileErrorType& ArgumentUnderflowError();
	static const MyCompileErrorType& AmbiguousError();

	// Interpreter Errors
	static const MyCompileErrorType& InterpreterError();
	static const MyCompileErrorType& InitializationError();
	static const MyCompileErrorType& DeinitializationError();

	std::vector<const MyCompileErrorType*> GetParentStack() const;
};

class MyCompileError
{
private:
	std::wstring ErrorMessage;
	MyErrorTraceback Traceback;
	const MyCompileErrorType& ErrorType;
	MyCompileError* CausalError = nullptr;

	MyCompileError(const MyCompileErrorType& error_type, const std::wstring& error_message, const MyErrorTraceback& traceback);
public:
	static MyCompileError UncatchableErrorType(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError CatchableErrorType(const std::wstring& error_message, const MyErrorTraceback& traceback);

	static MyCompileError RuntimeException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError RuntimeError(const std::wstring& error_message, const MyErrorTraceback& traceback);

	static MyCompileError ManualInterruptException(const std::wstring& error_message, const MyErrorTraceback& traceback);

	// IO Exceptions
	static MyCompileError IOException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError FileNotFoundException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError FileExistsException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError NotAFileException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError NotADirectoryException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError EOFException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError BrokenPipeException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ConnectionAbortedException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ConnectionRefusedException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ConnectionResetException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ConnectionTimedOutException(const std::wstring& error_message, const MyErrorTraceback& traceback);

	static MyCompileError ValueException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError TypeException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ArithmeticException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError IndexOutOfBoundsException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError KeyNotFoundException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError NullPointerException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError NullReferenceException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError AssertionException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError AttributeException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ImportException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError NotImplementedException(const std::wstring& error_message, const MyErrorTraceback& traceback);

	static MyCompileError OSError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError OSException(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError AccessException(const std::wstring& error_message, const MyErrorTraceback& traceback);

	// Memory Errors
	static MyCompileError MemoryError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError MemoryAccessError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError StackOverflowError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError MemoryCollisionError(const std::wstring& error_message, const MyErrorTraceback& traceback);

	// Compiler Errors
	static MyCompileError Success();
	static MyCompileError CompilerError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError SyntaxError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError CompilerImportError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ObjectNotFoundError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ObjectRedeclaredError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ConstModificationError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError TypeCastError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError CorruptError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError TypeQualificationError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ArgumentError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ArgumentOverflowError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError ArgumentUnderflowError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError AmbiguousError(const std::wstring& error_message, const MyErrorTraceback& traceback);

	// Interpreter Errors
	static MyCompileError InterpreterError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError InitializationError(const std::wstring& error_message, const MyErrorTraceback& traceback);
	static MyCompileError DeinitializationError(const std::wstring& error_message, const MyErrorTraceback& traceback);

	MyCompileError(const MyCompileError& other);
	MyCompileError(MyCompileError&& other) noexcept;
	~MyCompileError() noexcept;

	void Print(std::wostream& os) const;
	void PrintInner(std::wostream& os) const;

	bool CanCatchWith(const MyCompileErrorType& error_type) const;

	int ExitCode() const;

	MyErrorTraceback& GetTraceback();
	const MyErrorTraceback& GetTraceback() const;

	MyCompileError& AppendTraceback(const MyErrorTraceback::TracebackLevel& trace);
	MyCompileError& AppendTraceback(const MyErrorTraceback& traceback);

	MyCompileError& InsertTraceback(size_t index, const MyErrorTraceback::TracebackLevel& trace);
	MyCompileError& InsertTraceback(size_t index, const MyErrorTraceback& traceback);

	MyCompileError& CausedBy(const MyCompileError& error);
};

namespace CompileError
{
	namespace ObjectNotFoundError
	{
		MyCompileError ObjectNotFoundError(const std::wstring& object_name, const MyErrorTraceback& traceback);
	}

	namespace ObjectRedeclaredError
	{
		MyCompileError ObjectRedeclaredError(const std::wstring& object_name, const MyErrorTraceback& traceback);
	}

	namespace ConstModificationError
	{
		MyCompileError ConstModificationError(const std::wstring& object_name, const MyErrorTraceback& traceback);
		MyCompileError ImmutableModificationError(const std::wstring& object_name, const std::wstring& element_name, const MyErrorTraceback& traceback);
	}

	namespace TypeCastError
	{
		MyCompileError ImplicitTypeCastError(const std::wstring& src, const std::wstring& dst, const MyErrorTraceback& traceback);
		MyCompileError StaticTypeCastError(const std::wstring& src, const std::wstring& dst, const MyErrorTraceback& traceback);
		MyCompileError NonStorableCastError(const std::wstring& type, const MyErrorTraceback& traceback);
		MyCompileError NarrowingConversionError(const std::wstring& src, const std::wstring& dst, const MyErrorTraceback& traceback);
		MyCompileError CastError(const std::wstring& src, const std::wstring& dst, const MyErrorTraceback& traceback);
	}

	namespace CorruptError
	{
		MyCompileError CorruptClassError(const std::wstring& class_name, const MyErrorTraceback& traceback);
		//MyCompileError MultipleStrictFunctionsError(const std::vector<MyFunctionDef*>& functions, const std::wstring& function_name, const TypeArgumentList& type_arguments);
		//MyCompileError MultipleStrictMethodsError(const MyClassDef* cls, const std::vector<MyFunctionDef*>& methods, const TypeArgumentList& type_arguments);
		//MyCompileError MultipleStrictFunctionsError(const ClassDef* cls, const std::wstring& operator_token, const TypeArgumentList& type_arguments);
		MyCompileError InplaceAssignError(const MyErrorTraceback& traceback);
	}
}