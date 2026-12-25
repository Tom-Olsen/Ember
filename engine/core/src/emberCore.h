#pragma once



// Main header for EmberCore.
// Exposes all rendering, GPU resource, manager, and event functionality.



// Standart library:
#include <array>
#include <memory>
#include <string>
#include <vector>

// Basic functionality:
#include "eventSystem.h"
#include "emberMath.h"
#include "emberTime.h"
#include "logger.h"
#include "meshGenerator.h"

// Renderer/Compute:
#include "renderer.h"
#include "drawData.h"
#include "gizmo.h"
#include "compute.h"
#include "ssao.h"
#include "ssr.h"

// Gpu resources:
#include "buffer.h"
#include "instanceBuffer.h"
#include "bufferView.h"
#include "bufferTyped.h"
#include "callProperties.h"
#include "tripleBuffer.h"
#include "physicsTripleBufferState.h"
#include "texture1d.h"
#include "texture2d.h"
#include "texture2DOwner.h"
#include "texture3d.h"
#include "texture3DOwner.h"
#include "textureCube.h"
#include "textureCubeOwner.h"
#include "mesh.h"
#include "material.h"
#include "deferredMaterial.h"
#include "forwardMaterial.h"
#include "gizmoMaterial.h"
#include "shadowMaterial.h"
#include "computeShader.h"

// Managers:
#include "assetManager.h"
#include "bufferManager.h"
#include "computeShaderManager.h"
#include "materialManager.h"
#include "textureManager.h"

// Other:
#include "gpuSort.h"

// Common (core <-> backend) communication: (Not all included on purpose for now):
#include "commonCullMode.h"
#include "commonInput.h"
#include "commonLighting.h"

// Common Aliases:
namespace emberCore
{
    // Input aliasing:
    using Input = emberCommon::Input;
    using MouseButton = emberCommon::Input::MouseButton;
    using Key = emberCommon::Input::Key;
    using ControllerButton = emberCommon::Input::ControllerButton;
    using ControllerAxis = emberCommon::Input::ControllerAxis;

    using BufferUsage = emberCommon::BufferUsage;
    using ShadowType = emberCommon::ShadowType;
}