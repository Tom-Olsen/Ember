#include "spinGlobal.h"
#include "reflection.h"
using namespace emberCore;
using namespace emberEcs;
using namespace emberCommon;



namespace emberEngine
{
	// Public Methods:
	// Constructor/Destructor:
	SpinGlobal::SpinGlobal()
	{
		m_position = Float3::zero;
		m_speed = EulerDegrees(0.0f, 0.0f, 45.0f);
		m_rotationOrder = Uint3(1, 0, 2);
		m_spin = true;
	}
	SpinGlobal::~SpinGlobal()
	{

	}



	// Reflection callback:
	void SpinGlobal::RegisterReflection()
	{
		if (Reflection::IsRegistered<SpinGlobal>())
			return;

		Component::RegisterReflection();
		Reflection::Register<SpinGlobal>()
			.Base<Component>()
			.Property<&SpinGlobal::m_position>("position").Serializable()
			.Property<&SpinGlobal::m_speed>("speed").Serializable()
			.Property<&SpinGlobal::m_rotationOrder>("rotationOrder").Serializable();
	}



	// Setters:
	void SpinGlobal::SetPosition(const Float3& position)
	{
		m_position = position;
	}
	void SpinGlobal::SetSpeed(const EulerDegrees& speed)
	{
		m_speed = speed;
	}
	void SpinGlobal::SetRotationOrder(const Uint3& rotationOrder)
	{
		m_rotationOrder = rotationOrder;
	}



	// Overrides:
	void SpinGlobal::Update()
	{
		if (EventSystem::KeyDown(Input::Key::Enter))
			m_spin = !m_spin;

		if (m_spin == false)
			return;

		EulerRadians angles = (m_speed * Time::GetDeltaTime()).ToRadians();
		Float4x4 rotation = Float4x4::Rotate(angles, m_rotationOrder);
		Float4x4 translate = Float4x4::Translate(m_position);
		Float4x4 translateInverse = Float4x4::Translate(-m_position);

		Float4x4 localToWorldMatrix = GetTransform()->GetLocalToWorldMatrix();
		Float4x4 newLocalToWorldMatrix = translate * rotation * translateInverse * localToWorldMatrix;
		GetTransform()->SetLocalToWorldMatrix(newLocalToWorldMatrix);
	}
}