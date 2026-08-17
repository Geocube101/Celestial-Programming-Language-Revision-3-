#pragma once

#include <variant>

#include "CompileError.h"

template <typename SuccessType>
class BooleanResult
{
private:
	std::variant<SuccessType, MyCompileError> Data;
public:
	BooleanResult(const SuccessType& object) : Data(object) {};
	BooleanResult(const MyCompileError& error) : Data(error) {};

	template <typename NewSuccessType>
		requires std::is_convertible_v<SuccessType, NewSuccessType>
	BooleanResult<NewSuccessType> AsResult() const
	{
		if (*this) return static_cast<NewSuccessType>(this->GetData());
		else return this->GetError();
	}

	operator bool() const
	{
		return this->Data.index() == 0;
	}

	MyCompileError& GetError()
	{
		return std::get<MyCompileError>(this->Data);
	}
	SuccessType& GetData()
	{
		return std::get<SuccessType>(this->Data);
	}

	const MyCompileError& GetError() const
	{
		return std::get<MyCompileError>(this->Data);
	}
	const SuccessType& GetData() const
	{
		return std::get<SuccessType>(this->Data);
	}

	BooleanResult<SuccessType>& operator= (const BooleanResult<SuccessType>& other)
	{
		if (other.Data.index() == 0) this->Data = std::get<SuccessType>(other.Data);
		else this->Data.emplace<MyCompileError>(std::get<MyCompileError>(other.Data));
		return *this;
	}
};