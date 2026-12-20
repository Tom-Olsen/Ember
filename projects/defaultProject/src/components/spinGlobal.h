#pragma once
#include "emberEngine.h"



namespace emberEngine
{
	class SpinGlobal : public emberEcs::Component
	{
	private: // Members:
		Float3 m_position;
		EulerDegrees m_speed;
		Uint3 m_rotationOrder;
		bool m_spin;

	public: // Methods:
		// Constructor/Destructor:
		SpinGlobal();
		~SpinGlobal();

		// Reflection callback:
		void RegisterReflection() override;

		// Setters:
		void SetPosition(const Float3& position);
		void SetSpeed(const EulerDegrees& speed);
		void SetRotationOrder(const Uint3& rotationOrder);

		// Overrides:
		void Update() override;
	};
}