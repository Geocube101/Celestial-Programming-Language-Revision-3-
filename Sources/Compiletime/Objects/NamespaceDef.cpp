#include "../../../Headers/Compiletime/Objects/NamespaceDef.h"

#include "../../../Headers/Compiletime/Storage/LayerScope.h"
#include "../../../Headers/Compiletime/Storage/ObjectStorage.h"
#include "../../../Headers/Utility/Stream.h"
#include "../../../Headers/Compiletime/Objects/GeneralObject.h"
#include "../../../Headers/Compiletime/Result.h"

MyNamespaceDef::MyNamespaceDef() {}
MyNamespaceDef::MyNamespaceDef(const std::wstring& namespace_name, const MyAccessQualifiers& access_qualifiers) : NamespaceName(namespace_name), AccessQualifiers(access_qualifiers) {}

bool MyNamespaceDef::operator== (const MyNamespaceDef& other) const
{
	return this->AccessQualifiers == other.AccessQualifiers && this->NamespaceName == other.NamespaceName;
}

const MyAccessQualifiers& MyNamespaceDef::GetAccessQualifiers() const
{
	return this->AccessQualifiers;
}

const std::wstring& MyNamespaceDef::GetName() const
{
	return this->NamespaceName;
}

std::vector<MyGeneralObject> MyNamespaceDef::GetChildObjects(const std::wstring& name, MyObjectStorage* storage) const
{
	const MyLayerScope* layer = storage->GetLayerScopeFromObject(*this);
	if (layer == nullptr) throw std::runtime_error("You shouldn't be here");
	const std::vector<MyGeneralObject>& children = storage->GetAllObjectsInLayer(*layer);
	return Stream(children).Filter([&name](const MyGeneralObject& child) {return child.GetCalculatedNames().contains(name); }).Collect();
}