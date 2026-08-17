#include "../../Headers/Utility/Identifier.h"

CelestialIdentifier::CelestialIdentifier(celestial_stack_id stack_id, celestial_variable_id variable_id) : StackID(stack_id), VariableID(variable_id) {}
CelestialIdentifier::CelestialIdentifier(uint64_t packed) : StackID((packed >> 32) & 0xFFFFFFFF), VariableID(packed & 0xFFFFFFFF) {}

bool CelestialIdentifier::operator== (const CelestialIdentifier& other) const
{
	return this->StackID == other.StackID && this->VariableID == other.VariableID;
}

bool CelestialIdentifier::IsHeapAddress() const
{
	return this->StackID == 0;
}

celestial_stack_id CelestialIdentifier::GetStackID() const
{
	return this->StackID;
}

celestial_variable_id CelestialIdentifier::GetVariableID() const
{
	return this->VariableID;
}

CelestialIdentifier::operator uint64_t () const
{
	return (static_cast<uint64_t>(this->StackID) << 32) | this->VariableID;
}

std::ostream& operator<< (std::ostream& os, const CelestialIdentifier& id)
{
	os << std::format("<CelestialIdentifier StackID={} VariableID={}>", id.StackID, id.VariableID);
	return os;
}
std::wostream& operator<< (std::wostream& os, const CelestialIdentifier& id)
{
	os << std::format(L"<CelestialIdentifier StackID={} VariableID={}>", id.StackID, id.VariableID);
	return os;
}