#include "../../Headers/Runtime/Exceptions.h"

RuntimeException::RuntimeException() : std::runtime_error("") {}
RuntimeException::RuntimeException(const char* what) : std::runtime_error(what) {}
RuntimeException::RuntimeException(const std::string& what) : std::runtime_error(what) {}

const char* RuntimeException::what()
{
	return "RuntimeException";
}

InvalidPointerError::InvalidPointerError() {};
InvalidPointerError::InvalidPointerError(const CelestialIdentifier& ptr) : RuntimeException(std::format("Invalid pointer - {:08X}/{:08X}", ptr.GetStackID(), ptr.GetStackID())) {};
InvalidPointerError::InvalidPointerError(celestial_stack_id stack, celestial_variable_id variable) : RuntimeException(std::format("Invalid pointer - {:08X}/{:08X}", stack, variable)) {};