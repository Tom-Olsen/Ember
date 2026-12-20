#include "spinLocal.h"
#include "reflection.h"
using namespace emberCore;
using namespace emberEcs;
using namespace emberCommon;



namespace emberEngine
{
	// Public Methods:
	// Constructor/Destructor:
	SpinLocal::SpinLocal()
	{
		m_speed = Degrees(45.0f);
	}
	SpinLocal::~SpinLocal()
	{

	}



	// Reflection callback:
	void SpinLocal::RegisterReflection()
	{
		if (Reflection::IsRegistered<SpinLocal>())
			return;

		Component::RegisterReflection();
		Reflection::Register<SpinLocal>()
			.Base<Component>()
			.Property<&SpinLocal::GetSpeed, &SpinLocal::SetSpeed>("speed").Serializable().Inspectable();
	}



	void SpinLocal::SetSpeed(Degrees speed)
	{
		m_speed = speed;
	}
	Degrees SpinLocal::GetSpeed() const
	{
		return m_speed;
	}



	// Overrides:
	void SpinLocal::Update()
	{
		Float3x3 rotX = Float3x3::identity;
		Float3x3 rotZ = Float3x3::identity;

		if (EventSystem::KeyDownOrHeld(Input::Key::Right))
			rotZ *= Float3x3::RotateZ(-m_speed.ToRadians() * Time::GetDeltaTime());
		if (EventSystem::KeyDownOrHeld(Input::Key::Left))
			rotZ *= Float3x3::RotateZ(m_speed.ToRadians() * Time::GetDeltaTime());
		if (EventSystem::KeyDownOrHeld(Input::Key::Down))
			rotX *= Float3x3::RotateX(-m_speed.ToRadians() * Time::GetDeltaTime());
		if (EventSystem::KeyDownOrHeld(Input::Key::Up))
			rotX *= Float3x3::RotateX(m_speed.ToRadians() * Time::GetDeltaTime());

		GetTransform()->SetRotation(rotZ * GetTransform()->GetRotation3x3() * rotX);
	}
}