#pragma once

#include "StandardUtil.h"

class CelestialIdentifier
{
private:
	celestial_stack_id StackID;
	celestial_variable_id VariableID;
public:
	CelestialIdentifier(celestial_stack_id stack_id, celestial_variable_id variable_id);
	CelestialIdentifier(uint64_t packed);

	bool operator== (const CelestialIdentifier& other) const;

	bool IsHeapAddress() const;

	celestial_stack_id GetStackID() const;
	celestial_variable_id GetVariableID() const;

	operator uint64_t () const;

	friend std::ostream& operator<< (std::ostream& os, const CelestialIdentifier& id);
	friend std::wostream& operator<< (std::wostream& os, const CelestialIdentifier& id);
};