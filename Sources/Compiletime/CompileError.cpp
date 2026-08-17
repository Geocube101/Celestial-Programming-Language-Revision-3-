#include "../../Headers/Compiletime/CompileError.h"

#include "../../Headers/Compiletime/Objects/ClassDef.h"
#include "../../Headers/Compiletime/Objects/Functions.h"

/* MyErrorTraceback::TracebackLevel */
MyErrorTraceback::TracebackLevel::TracebackLevel(size_t line_number, size_t char_pos, const std::filesystem::path& file_name, const std::wstring& program_line) : LineNumber(line_number), CharacterOffset(char_pos), FileName(file_name), ProgramLine(program_line), CallerSig(nullptr) {}
MyErrorTraceback::TracebackLevel::TracebackLevel(size_t line_number, size_t char_pos, const std::filesystem::path& file_name, const std::wstring& program_line, const MyFunctionSignature& caller_signature) : LineNumber(line_number), CharacterOffset(char_pos), FileName(file_name), ProgramLine(program_line), CallerSig(new MyFunctionSignature(caller_signature)) {}
MyErrorTraceback::TracebackLevel::TracebackLevel(const TracebackLevel& other) : LineNumber(other.LineNumber), CharacterOffset(other.CharacterOffset), FileName(other.FileName), ProgramLine(other.ProgramLine)
{
	if (other.CallerSig != nullptr) this->CallerSig = new MyFunctionSignature(*other.CallerSig);
	else this->CallerSig = nullptr;
}
MyErrorTraceback::TracebackLevel::TracebackLevel(TracebackLevel&& other) noexcept : LineNumber(other.LineNumber), CharacterOffset(other.CharacterOffset), FileName(std::move(other.FileName)), ProgramLine(std::move(other.ProgramLine)), CallerSig(other.CallerSig)
{
	other.CallerSig = nullptr;
}
MyErrorTraceback::TracebackLevel::~TracebackLevel() noexcept
{
	if (this->CallerSig != nullptr) delete this->CallerSig;
}

MyErrorTraceback::TracebackLevel& MyErrorTraceback::TracebackLevel::operator= (const TracebackLevel& other)
{
	this->LineNumber = other.LineNumber;
	this->CharacterOffset = other.CharacterOffset;
	this->FileName = other.FileName;
	this->ProgramLine = other.ProgramLine;
	if (this->CallerSig != nullptr) delete this->CallerSig;
	if (other.CallerSig != nullptr) this->CallerSig = new MyFunctionSignature(*other.CallerSig);
	else this->CallerSig = nullptr;
	return *this;
}

size_t MyErrorTraceback::TracebackLevel::GetLineNumber() const
{
	return this->LineNumber;
}
size_t MyErrorTraceback::TracebackLevel::GetCharacterPos() const
{
	return this->CharacterOffset;
}
const std::filesystem::path& MyErrorTraceback::TracebackLevel::GetFileName() const
{
	return this->FileName;
}
const std::wstring& MyErrorTraceback::TracebackLevel::GetProgramLine() const
{
	return this->ProgramLine;
}
std::optional<MyFunctionSignature> MyErrorTraceback::TracebackLevel::GetCallerSignature() const
{
	if (this->CallerSig == nullptr) return std::nullopt;
	else return *this->CallerSig;
}

/* MyErrorTraceback::iterator */
MyErrorTraceback::iterator::iterator(MyErrorTraceback& tb, size_t index) : Traceback(tb), Index(index) {}

bool MyErrorTraceback::iterator::operator== (const iterator& other) const
{
	return &this->Traceback == &other.Traceback && this->Index == other.Index;
}

MyErrorTraceback::iterator MyErrorTraceback::iterator::operator++(int)
{
	iterator copy(*this);
	--this->Index;
	return copy;
}
MyErrorTraceback::iterator& MyErrorTraceback::iterator::operator++()
{
	--this->Index;
	return *this;
}

MyErrorTraceback::iterator MyErrorTraceback::iterator::operator--(int)
{
	iterator copy(*this);
	++this->Index;
	return copy;
}
MyErrorTraceback::iterator& MyErrorTraceback::iterator::operator--()
{
	++this->Index;
	return *this;
}

MyErrorTraceback::iterator MyErrorTraceback::iterator::operator+(int64_t offset)
{
	iterator copy(*this);
	copy.Index -= offset;
	return copy;
}
MyErrorTraceback::iterator MyErrorTraceback::iterator::operator-(int64_t offset)
{
	iterator copy(*this);
	copy.Index += offset;
	return copy;
}

MyErrorTraceback::TracebackLevel& MyErrorTraceback::iterator::operator* () const
{
	return this->Traceback.TracebackLevels.at(this->Index - 1);
}

MyErrorTraceback::TracebackLevel* MyErrorTraceback::iterator::operator-> () const
{
	return &this->Traceback.TracebackLevels.at(this->Index - 1);
}

/* MyErrorTraceback::const_iterator */
MyErrorTraceback::const_iterator::const_iterator(const MyErrorTraceback& tb, size_t index) : Traceback(tb), Index(index) {}

bool MyErrorTraceback::const_iterator::operator== (const const_iterator& other) const
{
	return &this->Traceback == &other.Traceback && this->Index == other.Index;
}

MyErrorTraceback::const_iterator MyErrorTraceback::const_iterator::operator++(int)
{
	const_iterator copy(*this);
	--this->Index;
	return copy;
}
MyErrorTraceback::const_iterator& MyErrorTraceback::const_iterator::operator++()
{
	--this->Index;
	return *this;
}

MyErrorTraceback::const_iterator MyErrorTraceback::const_iterator::operator--(int)
{
	const_iterator copy(*this);
	++this->Index;
	return copy;
}
MyErrorTraceback::const_iterator& MyErrorTraceback::const_iterator::operator--()
{
	++this->Index;
	return *this;
}

MyErrorTraceback::const_iterator MyErrorTraceback::const_iterator::operator+(int64_t offset)
{
	const_iterator copy(*this);
	copy.Index -= offset;
	return copy;
}
MyErrorTraceback::const_iterator MyErrorTraceback::const_iterator::operator-(int64_t offset)
{
	const_iterator copy(*this);
	copy.Index += offset;
	return copy;
}

const MyErrorTraceback::TracebackLevel& MyErrorTraceback::const_iterator::operator* () const
{
	return this->Traceback.TracebackLevels.at(this->Index - 1);
}

const MyErrorTraceback::TracebackLevel* MyErrorTraceback::const_iterator::operator-> () const
{
	return &this->Traceback.TracebackLevels.at(this->Index - 1);
}

/* ErrorTraceback */
MyErrorTraceback& MyErrorTraceback::Append(const MyErrorTraceback::TracebackLevel& trace)
{
	this->TracebackLevels.push_back(trace);
	return *this;
}
MyErrorTraceback& MyErrorTraceback::Append(const std::wstring& file_name, const std::wstring& line, size_t line_number, size_t char_pos)
{
	this->TracebackLevels.push_back({ line_number, char_pos, file_name, line });
	return *this;
}
MyErrorTraceback& MyErrorTraceback::Append(const std::wstring& file_name, const std::wstring& line, size_t line_number, size_t char_pos, const MyFunctionSignature& caller_signature)
{
	this->TracebackLevels.push_back({ line_number, char_pos, file_name, line, caller_signature });
	return *this;
}

MyErrorTraceback& MyErrorTraceback::Insert(size_t index, const MyErrorTraceback::TracebackLevel& trace)
{
	this->TracebackLevels.insert(this->TracebackLevels.begin() + index, trace);
	return *this;
}
MyErrorTraceback& MyErrorTraceback::Insert(size_t index, const std::wstring& file_name, const std::wstring& line, size_t line_number, size_t char_pos)
{
	this->TracebackLevels.insert(this->TracebackLevels.begin() + index, { line_number, char_pos, file_name, line });
	return *this;
}
MyErrorTraceback& MyErrorTraceback::Insert(size_t index, const std::wstring& file_name, const std::wstring& line, size_t line_number, size_t char_pos, const MyFunctionSignature& caller_signature)
{
	this->TracebackLevels.insert(this->TracebackLevels.begin() + index, { line_number, char_pos, file_name, line, caller_signature });
	return *this;
}

MyErrorTraceback::iterator MyErrorTraceback::begin()
{
	return iterator(*this, this->TracebackLevels.size());
}
MyErrorTraceback::iterator MyErrorTraceback::end()
{
	return iterator(*this, 0);
}

MyErrorTraceback::const_iterator MyErrorTraceback::begin() const
{
	return const_iterator(*this, this->TracebackLevels.size());
}
MyErrorTraceback::const_iterator MyErrorTraceback::end() const
{
	return const_iterator(*this, 0);
}

/* MyCompileErrorType */
const MyCompileErrorType& MyCompileErrorType::UncatchableErrorType()
{
	static MyCompileErrorType type(L"UncatchableError", 1, false);
	return type;
}
const MyCompileErrorType& MyCompileErrorType::CatchableErrorType()
{
	static MyCompileErrorType type(L"CatchableError", 1, true);
	return type;
}

const MyCompileErrorType& MyCompileErrorType::RuntimeException()
{
	static MyCompileErrorType type(L"RuntimeException", { MyCompileErrorType::CatchableErrorType() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::RuntimeError()
{
	static MyCompileErrorType type(L"RuntimeError", { MyCompileErrorType::UncatchableErrorType() });
	return type;
}

const MyCompileErrorType& MyCompileErrorType::ManualInterruptException()
{
	static MyCompileErrorType type(L"ManualInterruptException", -1, true, { MyCompileErrorType::RuntimeException() });
	return type;
}

// IO Exceptions
const MyCompileErrorType& MyCompileErrorType::IOException()
{
	static MyCompileErrorType type(L"IOException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::FileNotFoundException()
{
	static MyCompileErrorType type(L"FileNotFoundException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::FileExistsException()
{
	static MyCompileErrorType type(L"FileExistsException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::NotAFileException()
{
	static MyCompileErrorType type(L"NotAFileException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::NotADirectoryException()
{
	static MyCompileErrorType type(L"NotADirectoryException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::EOFException()
{
	static MyCompileErrorType type(L"EOFException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::BrokenPipeException()
{
	static MyCompileErrorType type(L"BrokenPipeException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ConnectionAbortedException()
{
	static MyCompileErrorType type(L"ConnectionAbortedException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ConnectionRefusedException()
{
	static MyCompileErrorType type(L"ConnectionRefusedException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ConnectionResetException()
{
	static MyCompileErrorType type(L"ConnectionResetException", { MyCompileErrorType::IOException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ConnectionTimedOutException()
{
	static MyCompileErrorType type(L"ConnectionTimedOutException", { MyCompileErrorType::IOException() });
	return type;
}

const MyCompileErrorType& MyCompileErrorType::ValueException()
{
	static MyCompileErrorType type(L"ValueException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::TypeException()
{
	static MyCompileErrorType type(L"TypeException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ArithmeticException()
{
	static MyCompileErrorType type(L"ArithmeticException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::IndexOutOfBoundsException()
{
	static MyCompileErrorType type(L"IndexOutOfBoundsException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::KeyNotFoundException()
{
	static MyCompileErrorType type(L"KeyNotFoundException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::NullPointerException()
{
	static MyCompileErrorType type(L"NullPointerException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::NullReferenceException()
{
	static MyCompileErrorType type(L"NullReferenceException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::AssertionException()
{
	static MyCompileErrorType type(L"AssertionException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::AttributeException()
{
	static MyCompileErrorType type(L"AttributeException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ImportException()
{
	static MyCompileErrorType type(L"ImportException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::NotImplementedException()
{
	static MyCompileErrorType type(L"NotImplementedException", { MyCompileErrorType::RuntimeException() });
	return type;
}

const MyCompileErrorType& MyCompileErrorType::OSError()
{
	static MyCompileErrorType type(L"OSError", { MyCompileErrorType::RuntimeError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::OSException()
{
	static MyCompileErrorType type(L"OSException", { MyCompileErrorType::RuntimeException() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::AccessException()
{
	static MyCompileErrorType type(L"AccessException", { MyCompileErrorType::OSException() });
	return type;
}

const MyCompileErrorType& MyCompileErrorType::SystemExitError()
{
	static MyCompileErrorType type(L"SystemExitError", { MyCompileErrorType::OSError() });
	return type;
}

// Memory Errors
const MyCompileErrorType& MyCompileErrorType::MemoryError()
{
	static MyCompileErrorType type(L"MemoryError", { MyCompileErrorType::RuntimeError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::MemoryAccessError()
{
	static MyCompileErrorType type(L"MemoryAccessError", { MyCompileErrorType::MemoryError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::StackOverflowError()
{
	static MyCompileErrorType type(L"StackOverflowError", { MyCompileErrorType::MemoryError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::MemoryCollisionError()
{
	static MyCompileErrorType type(L"MemoryCollisionError", { MyCompileErrorType::MemoryError() });
	return type;
}

// Compiler Errors
const MyCompileErrorType& MyCompileErrorType::Success()
{
	static MyCompileErrorType type(L"Success", 0, false, { MyCompileErrorType::UncatchableErrorType() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::CompilerError()
{
	static MyCompileErrorType type(L"CompilerError", -2, false, { MyCompileErrorType::UncatchableErrorType() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::SyntaxError()
{
	static MyCompileErrorType type(L"SyntaxError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::CompilerImportError()
{
	static MyCompileErrorType type(L"CompilerImportError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ObjectNotFoundError()
{
	static MyCompileErrorType type(L"ObjectNotFoundError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ObjectRedeclaredError()
{
	static MyCompileErrorType type(L"ObjectRedeclaredError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ConstModificationError()
{
	static MyCompileErrorType type(L"ConstModificationError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::TypeCastError()
{
	static MyCompileErrorType type(L"TypeCastError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::CorruptError()
{
	static MyCompileErrorType type(L"CorruptError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::TypeQualificationError()
{
	static MyCompileErrorType type(L"TypeQualificationError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ArgumentError()
{
	static MyCompileErrorType type(L"ArgumentError", { MyCompileErrorType::CompilerError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ArgumentOverflowError()
{
	static MyCompileErrorType type(L"ArgumentOverflowError", { MyCompileErrorType::ArgumentError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::ArgumentUnderflowError()
{
	static MyCompileErrorType type(L"ArgumentUnderflowError", { MyCompileErrorType::ArgumentError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::AmbiguousError()
{
	static MyCompileErrorType type(L"AmbiguousError", { MyCompileErrorType::CompilerError() });
	return type;
}

// Interpreter Errors
const MyCompileErrorType& MyCompileErrorType::InterpreterError()
{
	static MyCompileErrorType type(L"InterpreterError", -3, false, { MyCompileErrorType::UncatchableErrorType() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::InitializationError()
{
	static MyCompileErrorType type(L"InitializationError", { MyCompileErrorType::InterpreterError() });
	return type;
}
const MyCompileErrorType& MyCompileErrorType::DeinitializationError()
{
	static MyCompileErrorType type(L"DeinitializationError", { MyCompileErrorType::InterpreterError() });
	return type;
}

MyCompileErrorType::MyCompileErrorType(const std::wstring& error_name, int error_code, bool catchable, const std::vector<MyCompileErrorType>& supers) : ErrorName(error_name), ErrorCode(error_code), Catchable(catchable), Supers(supers) {}
MyCompileErrorType::MyCompileErrorType(const std::wstring& error_name, const std::vector<MyCompileErrorType>& supers) : ErrorName(error_name), Supers(supers), ErrorCode(supers.front().ErrorCode), Catchable(supers.front().Catchable) {}

void MyCompileErrorType::GetParentStack(std::vector<const MyCompileErrorType*>& parents) const
{
	for (const MyCompileErrorType& super : this->Supers)
	{
		if (std::find(parents.begin(), parents.end(), &super) != parents.end()) continue;
		parents.push_back(&super);
		super.GetParentStack(parents);
	}
}

std::vector<const MyCompileErrorType*> MyCompileErrorType::GetParentStack() const
{
	std::vector<const MyCompileErrorType*> parents;

	for (const MyCompileErrorType& super : this->Supers)
	{
		if (std::find(parents.begin(), parents.end(), &super) != parents.end()) continue;
		parents.push_back(&super);
		super.GetParentStack(parents);
	}

	return parents;
}

/* CompileError */
MyCompileError MyCompileError::UncatchableErrorType(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::UncatchableErrorType(), error_message, traceback);
}
MyCompileError MyCompileError::CatchableErrorType(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::CatchableErrorType(), error_message, traceback);
}

MyCompileError MyCompileError::RuntimeException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::RuntimeException(), error_message, traceback);
}
MyCompileError MyCompileError::RuntimeError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::RuntimeError(), error_message, traceback);
}

MyCompileError MyCompileError::ManualInterruptException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ManualInterruptException(), error_message, traceback);
}

// IO Exceptions
MyCompileError MyCompileError::IOException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::IOException(), error_message, traceback);
}
MyCompileError MyCompileError::FileNotFoundException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::FileNotFoundException(), error_message, traceback);
}
MyCompileError MyCompileError::FileExistsException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::FileExistsException(), error_message, traceback);
}
MyCompileError MyCompileError::NotAFileException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::NotAFileException(), error_message, traceback);
}
MyCompileError MyCompileError::NotADirectoryException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::NotADirectoryException(), error_message, traceback);
}
MyCompileError MyCompileError::EOFException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::EOFException(), error_message, traceback);
}
MyCompileError MyCompileError::BrokenPipeException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::BrokenPipeException(), error_message, traceback);
}
MyCompileError MyCompileError::ConnectionAbortedException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ConnectionAbortedException(), error_message, traceback);
}
MyCompileError MyCompileError::ConnectionRefusedException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ConnectionRefusedException(), error_message, traceback);
}
MyCompileError MyCompileError::ConnectionResetException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ConnectionResetException(), error_message, traceback);
}
MyCompileError MyCompileError::ConnectionTimedOutException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ConnectionTimedOutException(), error_message, traceback);
}

MyCompileError MyCompileError::ValueException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ValueException(), error_message, traceback);
}
MyCompileError MyCompileError::TypeException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::TypeException(), error_message, traceback);
}
MyCompileError MyCompileError::ArithmeticException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ArithmeticException(), error_message, traceback);
}
MyCompileError MyCompileError::IndexOutOfBoundsException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::IndexOutOfBoundsException(), error_message, traceback);
}
MyCompileError MyCompileError::KeyNotFoundException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::KeyNotFoundException(), error_message, traceback);
}
MyCompileError MyCompileError::NullPointerException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::NullPointerException(), error_message, traceback);
}
MyCompileError MyCompileError::NullReferenceException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::NullReferenceException(), error_message, traceback);
}
MyCompileError MyCompileError::AssertionException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::AssertionException(), error_message, traceback);
}
MyCompileError MyCompileError::AttributeException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::AttributeException(), error_message, traceback);
}
MyCompileError MyCompileError::ImportException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ImportException(), error_message, traceback);
}
MyCompileError MyCompileError::NotImplementedException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::NotImplementedException(), error_message, traceback);
}

MyCompileError MyCompileError::OSError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::OSError(), error_message, traceback);
}
MyCompileError MyCompileError::OSException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::OSException(), error_message, traceback);
}
MyCompileError MyCompileError::AccessException(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::AccessException(), error_message, traceback);
}

// Memory Errors
MyCompileError MyCompileError::MemoryError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::MemoryError(), error_message, traceback);
}
MyCompileError MyCompileError::MemoryAccessError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::MemoryAccessError(), error_message, traceback);
}
MyCompileError MyCompileError::StackOverflowError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::StackOverflowError(), error_message, traceback);
}
MyCompileError MyCompileError::MemoryCollisionError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::MemoryCollisionError(), error_message, traceback);
}

// Compiler Errors
MyCompileError MyCompileError::Success()
{
	return MyCompileError(MyCompileErrorType::Success(), L"", MyErrorTraceback());
}
MyCompileError MyCompileError::CompilerError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::CompilerError(), error_message, traceback);
}
MyCompileError MyCompileError::SyntaxError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::SyntaxError(), error_message, traceback);
}
MyCompileError MyCompileError::CompilerImportError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::CompilerImportError(), error_message, traceback);
}
MyCompileError MyCompileError::ObjectNotFoundError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ObjectNotFoundError(), error_message, traceback);
}
MyCompileError MyCompileError::ObjectRedeclaredError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ObjectRedeclaredError(), error_message, traceback);
}
MyCompileError MyCompileError::ConstModificationError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ConstModificationError(), error_message, traceback);
}
MyCompileError MyCompileError::TypeCastError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::TypeCastError(), error_message, traceback);
}
MyCompileError MyCompileError::CorruptError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::CorruptError(), error_message, traceback);
}
MyCompileError MyCompileError::TypeQualificationError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::TypeQualificationError(), error_message, traceback);
}
MyCompileError MyCompileError::ArgumentError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ArgumentError(), error_message, traceback);
}
MyCompileError MyCompileError::ArgumentOverflowError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ArgumentOverflowError(), error_message, traceback);
}
MyCompileError MyCompileError::ArgumentUnderflowError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::ArgumentUnderflowError(), error_message, traceback);
}
MyCompileError MyCompileError::AmbiguousError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::AmbiguousError(), error_message, traceback);
}

// Interpreter Errors
MyCompileError MyCompileError::InterpreterError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::InterpreterError(), error_message, traceback);
}
MyCompileError MyCompileError::InitializationError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::InitializationError(), error_message, traceback);
}
MyCompileError MyCompileError::DeinitializationError(const std::wstring& error_message, const MyErrorTraceback& traceback)
{
	return MyCompileError(MyCompileErrorType::DeinitializationError(), error_message, traceback);
}

MyCompileError::MyCompileError(const MyCompileErrorType& error_type, const std::wstring& error_message, const MyErrorTraceback& traceback) : ErrorType(error_type), ErrorMessage(error_message), Traceback(traceback) {}
MyCompileError::MyCompileError(const MyCompileError& other) : ErrorType(other.ErrorType), ErrorMessage(other.ErrorMessage), Traceback(other.Traceback), CausalError(other.CausalError) {}
MyCompileError::MyCompileError(MyCompileError&& other) noexcept : ErrorType(other.ErrorType), ErrorMessage(other.ErrorMessage), Traceback(other.Traceback), CausalError(other.CausalError)
{
	other.CausalError = nullptr;
}
MyCompileError::~MyCompileError() noexcept
{
	if (this->CausalError == nullptr) return;
	delete this->CausalError;
	this->CausalError = nullptr;
}

void MyCompileError::Print(std::wostream& os) const
{
	os << "\n\033[38;2;255;0;0m\033[7m\033[1m//////////////////////// -=[ Celestial Error ]=- ////////////////////////\033[27m\033[22m\n\n\
 - - - - - - - - - - - - - - - - - - - -\n Stack Traceback (most recent call last)\n - - - - - - - - - - - - - - - - - - - -\n\n";
	this->PrintInner(os);
	os << "\n - - - - - - - - - - - - - - - - - - - -\n\n        \033[7m--[ " << this->ErrorType.ErrorName << " ]--\033[27m\n\n Error Message:";
	for (const std::wstring& line : STRING::split(this->ErrorMessage, L"\n")) if (line.length() > 0) os << "\n ... " << line;
	os << "\n\n - - - - - - - - - - - - - - - - - - - -\033[0m\n";
}
void MyCompileError::PrintInner(std::wostream& os) const
{
	if (this->CausalError != nullptr)
	{
		this->CausalError->PrintInner(os);
		os << "\n / The previous error was the direct cause of the following error / \n";
	}

	os << " [ Traceback ]:\n";

	for (const MyErrorTraceback::TracebackLevel& level : this->Traceback)
	{
		const std::optional<MyFunctionSignature>& caller = level.GetCallerSignature();
		size_t char_pos = level.GetCharacterPos();
		size_t lineno = level.GetLineNumber();

		os << "\n ... [ Trace Frame ]:\n ... ... Erroneous File   --> " << level.GetFileName() << "\n";
		if (caller.has_value()) os << " ... ... Erroneous Caller--> " << caller->GetReturnType().ToString() << "(*" << caller->GetCallerName() << ")" << caller->GetParameters().ToString() << "\n";
		os << L" ... ... Erroneous Line   --> (Line " << lineno << ") " << level.GetProgramLine() << "\n";

		if (char_pos != MAXUINT64)
		{
			uint16_t digit_count = static_cast<uint16_t>(floor(log10(lineno))) + 1;
			std::wstring digit_spacing(digit_count, ' ');
			std::wstring char_spacing(char_pos, ' ');
			os << " ... ...                            " << digit_spacing << "  " << char_spacing << "^\n";
			os << " ... ...                            " << digit_spacing << "  " << char_spacing << "HERE\n";
		}
	}
}

bool MyCompileError::CanCatchWith(const MyCompileErrorType& error_type) const
{
	if (!this->ErrorType.Catchable) return false;
	const std::vector<const MyCompileErrorType*>& parents = error_type.GetParentStack();
	return std::find(parents.begin(), parents.end(), &error_type) != parents.end();
}

int MyCompileError::ExitCode() const
{
	return this->ErrorType.ErrorCode;
}

MyErrorTraceback& MyCompileError::GetTraceback()
{
	return this->Traceback;
}
const MyErrorTraceback& MyCompileError::GetTraceback() const
{
	return this->Traceback;
}

MyCompileError& MyCompileError::AppendTraceback(const MyErrorTraceback::TracebackLevel& trace)
{
	this->Traceback.Append(trace);
	return *this;
}
MyCompileError& MyCompileError::AppendTraceback(const MyErrorTraceback& traceback)
{
	for (const MyErrorTraceback::TracebackLevel& trace : traceback) this->Traceback.Append(trace);
	return *this;
}

MyCompileError& MyCompileError::InsertTraceback(size_t index, const MyErrorTraceback::TracebackLevel& trace)
{
	this->Traceback.Insert(index, trace);
	return *this;
}
MyCompileError& MyCompileError::InsertTraceback(size_t index, const MyErrorTraceback& traceback)
{
	for (const MyErrorTraceback::TracebackLevel& trace : traceback) this->Traceback.Insert(index++, trace);
	return *this;
}

MyCompileError& MyCompileError::CausedBy(const MyCompileError& error)
{
	if (this->CausalError == nullptr) this->CausalError = new MyCompileError(error);
	else this->CausalError->CausedBy(error);
	return *this;
}

namespace CompileError
{
	namespace ObjectNotFoundError
	{
		MyCompileError ObjectNotFoundError(const std::wstring& object_name, const MyErrorTraceback& traceback)
		{
			return MyCompileError::ObjectNotFoundError(L"Object with literal ID [ " + object_name + L" ] does not exist", traceback);
		}
	}

	namespace ObjectRedeclaredError
	{
		MyCompileError ObjectRedeclaredError(const std::wstring& object_name, const MyErrorTraceback& traceback)
		{
			return MyCompileError::ObjectNotFoundError(L"Object with literal ID [ " + object_name + L" ] already declared", traceback);
		}
	}

	namespace ConstModificationError
	{
		MyCompileError ConstModificationError(const std::wstring& object_name, const MyErrorTraceback& traceback)
		{
			return MyCompileError::ObjectNotFoundError(L"Attempt to modify constant declared memory\nObject with literal ID [ " + object_name + L" ] is 'const' qualified", traceback);
		}
		MyCompileError ImmutableModificationError(const std::wstring& object_name, const std::wstring& element_name, const MyErrorTraceback& traceback)
		{
			return MyCompileError::ObjectNotFoundError(L"Attempt to modify constant declared memory\nElement with literal ID [ " + object_name + L'[' + element_name + L']' + L" ] is 'immute' qualified", traceback);
		}
	}

	namespace TypeCastError
	{
		MyCompileError ImplicitTypeCastError(const std::wstring& src, const std::wstring& dst, const MyErrorTraceback& traceback)
		{
			return MyCompileError::TypeCastError(L"Cannot implicitly cast object of type [ " + src + L" ] to object of type [ " + dst + L" ]", traceback);
		}
		MyCompileError StaticTypeCastError(const std::wstring& src, const std::wstring& dst, const MyErrorTraceback& traceback)
		{
			return MyCompileError::TypeCastError(L"Cannot static cast object of type [ " + src + L" ] to object of type [ " + dst + L" ]", traceback);
		}
		MyCompileError NonStorableCastError(const std::wstring& type, const MyErrorTraceback& traceback)
		{
			return MyCompileError::TypeCastError(L"Cannot cast to non-storable type [ " + type + L" ]", traceback);
		}
		MyCompileError NarrowingConversionError(const std::wstring& src, const std::wstring& dst, const MyErrorTraceback& traceback)
		{
			return MyCompileError::TypeCastError(L"Implicit narrowing conversion from object of type [ " + src + L" ] to object of type [ " + dst + L" ]", traceback);
		}
		MyCompileError CastError(const std::wstring& src, const std::wstring& dst, const MyErrorTraceback& traceback)
		{
			return MyCompileError::TypeCastError(L"Cannot cast object of type [ " + src + L" ] to object of type [ " + dst + L" ]", traceback);
		}
	}

	namespace CorruptError
	{
		MyCompileError CorruptClassError(const std::wstring& class_name, const MyErrorTraceback& traceback)
		{
			return MyCompileError::CorruptError(L"Class pointed to by literal ID [ " + class_name + L" ] does not exist", traceback);
		}
		MyCompileError InplaceAssignError(const MyErrorTraceback& traceback)
		{
			return MyCompileError::CorruptError(L"Inplace-argument assign did not return original variable", traceback);
		}
	}
}