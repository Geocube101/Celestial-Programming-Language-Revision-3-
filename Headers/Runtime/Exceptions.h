#pragma once

#include <format>
#include <stdexcept>
#include <string>

#include "../Utility/StandardUtil.h"
#include "../Utility/Identifier.h"

class RuntimeException : public std::runtime_error
{
public:
	RuntimeException();
	RuntimeException(const char* what);
	RuntimeException(const std::string& what);

	const char* what();
};

class MemoryBlockExceeded : public RuntimeException {};

class InvalidPointerError : public RuntimeException
{
public:
	InvalidPointerError();
	InvalidPointerError(const CelestialIdentifier& ptr);
	InvalidPointerError(celestial_stack_id stack, celestial_variable_id variable);
};