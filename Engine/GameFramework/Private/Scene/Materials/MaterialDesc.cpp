#include "PCH.h"

#include "Scene/Materials/MaterialDesc.h"

const Assets::CookedTextureReference* MaterialDesc::FindTextureReference(TextureGroup textureGroup) const noexcept
{
	for (const Assets::CookedTextureReference& textureReference : textureReferences)
	{
		if (textureReference.textureGroup == textureGroup)
		{
			return &textureReference;
		}
	}

	return nullptr;
}
