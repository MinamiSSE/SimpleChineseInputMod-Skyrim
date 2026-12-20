#pragma once

class Configs : public Singleton<Configs>
{
public:
	static inline std::int32_t iCandidateSize{ 8 };
	static inline bool bDebug{ false };
	static inline bool bUseTSF{ true };
	static inline float fUiScale{ 1.0f };
};
