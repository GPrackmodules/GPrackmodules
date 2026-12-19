//
// ChainMixerModule class
// ====================
// Base class for all chain mixer modules. Handles
// everything to do with chaining and offers generic
// handling of mute/solo or generic bool parameters.
//

#include "plugin.h"
#include "ChainMixerModule.h"

#include "ChainMixerChannel.h"
#include "ChainMixerExtChannel.h"
#include "ChainMixerMain.h"
#include "ChainMixerAux.h"
#include "ChainMixerSeparator.h"

const float g_fMinus3dB = sqrt(0.5f);

ChainMixerModule::ChainMixerModule(ModuleType eType) :
	m_eType(eType)
{
}

/*static*/ std::string ChainMixerModule::TypeString(ModuleType eType)
{
	switch (eType)
	{
		case ModuleType::Channel: return "Channel";
		case ModuleType::ExtChannel: return	 "Extended Channel";
		case ModuleType::Main: return "Main";
		case ModuleType::Aux: return "Aux";
		default: return "Unknown";
	}
}

void ChainMixerModule::QueueMuteSoloEvent(bool bPressed, int nParanId, bool bShift, bool bCtrl)
{
	lock_guard<mutex> lg(m_mtxMuteSolo);
	m_queMuteSoloEvents.emplace(bPressed, nParanId, bShift, bCtrl);
}

void ChainMixerModule::ClearNeighborMuteSolo(bool bIsMute, bool bSaveCurrent, struct MultiParamChange& rHistoryBuf) const
{
	// Modules to the left
	auto pModule = dynamic_cast<ChainMixerModule*>(leftExpander.module);
	while (pModule != nullptr)
	{
		if (!pModule->Disabled())
		{
			if (bIsMute)
				pModule->SetMuteExternal(false, rHistoryBuf);
			else
				pModule->SetSoloExternal(false, bSaveCurrent, rHistoryBuf);
		}
		pModule = dynamic_cast<ChainMixerModule*>(pModule->leftExpander.module);
	}
	// Modules to the right
	pModule = dynamic_cast<ChainMixerModule*>(rightExpander.module);
	while (pModule != nullptr)
	{
		if (!pModule->Disabled())
		{
			if (bIsMute)
				pModule->SetMuteExternal(false, rHistoryBuf);
			else
				pModule->SetSoloExternal(false, bSaveCurrent, rHistoryBuf);
		}
		pModule = dynamic_cast<ChainMixerModule*>(pModule->rightExpander.module);
	}
}

void ChainMixerModule::RestoreNeighborSolo(MultiParamChange &rHistoryBuf) const
{
	// Modules to the left
	auto pModule = dynamic_cast<ChainMixerModule*>(leftExpander.module);
	while (pModule != nullptr)
	{
		if (!pModule->Disabled())
			pModule->RestoreSoloExternal(rHistoryBuf);
		pModule = dynamic_cast<ChainMixerModule*>(pModule->leftExpander.module);
	}
	// Modules to the right
	pModule = dynamic_cast<ChainMixerModule*>(rightExpander.module);
	while (pModule != nullptr)
	{
		if (!pModule->Disabled())
			pModule->RestoreSoloExternal(rHistoryBuf);
		pModule = dynamic_cast<ChainMixerModule*>(pModule->rightExpander.module);
	}
}

bool ChainMixerModule::MuteSoloEventFromQueue(MuteSoloEvent& event)
{
	if (m_queMuteSoloEvents.empty())
		return false;
	event = m_queMuteSoloEvents.front();
	m_queMuteSoloEvents.pop();
	return true;
}

bool ChainMixerModule::HandleMute(int nParam, bool bForce /*= false*/)
{
	lock_guard<mutex> lg(m_mtxMuteSolo);
	bool bMute = params[nParam].getValue() > 0.5f;
	bool bChanged = bMute != m_bMute;
	if (bChanged || bForce)
		m_bMute = bMute;
	return bChanged;
}

bool ChainMixerModule::HandleSolo(int nParam, bool bForce /*= false*/)
{
	lock_guard<mutex> lg(m_mtxMuteSolo);
	bool bSolo = params[nParam].getValue() > 0.5f;
	bool bChanged = bSolo != m_bSolo;
	if (bChanged || bForce)
		m_bSolo = bSolo;
	return bChanged;
}
bool ChainMixerModule::HandleBoolParam(bool& rValue, int nParam, bool bForce /*= false*/)
{
	bool bValue = params[nParam].getValue() > 0.5f;
	bool bChanged = bValue != rValue;
	if (bChanged || bForce)
		rValue = bValue;
	return bChanged;
}

void ChainMixerModule::DetermineTypeInstance(const Model* pModel)
{
	int nSameTypeCount = 0;
	for (Module* pModule = leftExpander.module; pModule != nullptr; pModule = pModule->leftExpander.module)
	{
		Model* pNeighborModel = pModule->model;
		if (pNeighborModel == pModel ||
			(pModel == the_pChainMixerChannelModel && pNeighborModel == the_pChainMixerExtChannelModel) || // Channel and ChnExt are nombered the same
			(pModel == the_pChainMixerExtChannelModel && pNeighborModel == the_pChainMixerChannelModel))
		{
			nSameTypeCount++;
		}
		else
		{
			if (pNeighborModel->plugin != the_pPluginInstance)
				break;
			if (strncmp(pNeighborModel->slug.c_str(), "ChainMixer", 10) != 0)
				break;
		}
	}
	m_nTypeInstance = nSameTypeCount + 1;
}


void ChainMixerModule::ExamineChain(const Model* pModel, bool* pMainPresent /*= nullptr*/, bool* pAnyChannelSolo /*= nullptr*/, class ChainMixerAuxModule** ppAuxModule /*= nullptr*/)
{
	int nSameTypeCount = 0;
	for (Module* pModule = leftExpander.module; pModule != nullptr; pModule = pModule->leftExpander.module)
	{
		Model* pNeighborModel = pModule->getModel();
		// go left and count channel/ext channel modules
		if (pNeighborModel == the_pChainMixerChannelModel || pNeighborModel == the_pChainMixerExtChannelModel)
		{
			auto pMixerModule = static_cast<ChainMixerModule*>(pModule);
			if (pAnyChannelSolo != nullptr && pMixerModule->Solo())
				*pAnyChannelSolo = true;
			if (IsChannelModule())
				nSameTypeCount++;
		}
		else
		{
			if (pNeighborModel->plugin != the_pPluginInstance)
				break;
			if (strncmp(pNeighborModel->slug.c_str(), "ChainMixer", 10) != 0)
				break;

			if (pModel == pNeighborModel)
				++nSameTypeCount;
			if (pNeighborModel == the_pChainMixerMainModel && pMainPresent != nullptr)
				*pMainPresent = true;
			else if (pNeighborModel == the_pChainMixerAuxModel)
			{
				if (ppAuxModule != nullptr && *ppAuxModule == nullptr)
					*ppAuxModule = dynamic_cast<ChainMixerAuxModule*>(pModule);
			}
		}
	}
	m_nTypeInstance = nSameTypeCount + 1;
	if (pMainPresent != nullptr || ppAuxModule != nullptr)
	{
		//go right, only look for main and auxmodules
		for (Module* pModule = rightExpander.module; pModule != nullptr; pModule = pModule->rightExpander.module)
		{
			Model* pNeighborModel = pModule->getModel();
			if (pNeighborModel->plugin != the_pPluginInstance)
				break;
			if (strncmp(pNeighborModel->slug.c_str(), "ChainMixer", 10) != 0)
				break;

			if (pNeighborModel == the_pChainMixerMainModel && pMainPresent != nullptr)
				*pMainPresent = true;
			else if (pNeighborModel == the_pChainMixerAuxModel)
			{
				if (ppAuxModule != nullptr && *ppAuxModule == nullptr)
					*ppAuxModule = static_cast<ChainMixerAuxModule*>(pModule);
			}
		}
	}
}

