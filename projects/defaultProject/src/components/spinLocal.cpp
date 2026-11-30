#include "spinLocal.h"
using namespace emberCore;
using namespace emberEcs;
using namespace emberCommon;



namespace emberEngine
{
	// Constructor/Destructor:
	SpinLocal::SpinLocal(Degrees speed)
	{
		m_speed = speed;
	}
	SpinLocal::~SpinLocal()
	{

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

		GetTransform().Get()->SetRotationMatrix(rotZ * GetTransform().Get()->GetRotation3x3() * rotX);
	}
}