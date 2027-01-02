/*
    Copyright (c) 2007-2009 Cyrus Daboo. All rights reserved.
    
    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at
    
        http://www.apache.org/licenses/LICENSE-2.0
    
    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/


// Code for IMAP client class

#include "CIMAPClient.h"
#include "CINETClientResponses.h"
#include "CINETCommon.h"
#include "CTCPException.h"

#include <algorithm>

#include "CAddress.h"
#include "CAddressList.h"
#include "CAttachment.h"
#include "CCharsetManager.h"
#include "CCharSpecials.h"
#include "CEnvelope.h"
#include "CFilter.h"
#include "CLocalMessage.h"
#include "CMailControl.h"
#include "CMbox.h"
#include "CMessage.h"
#include "CMIMESupport.h"
#include "CMulberryApp.h"
#if __dest_os == __mac_os || __dest_os == __mac_os_x
#include "CMulberryCommon.h"
#endif
#include "CPreferences.h"
#include "CQuotas.h"
#include "CRFC822.h"
#include "CSMTPCommon.h"
#include "CSearchItem.h"
#include "CSequence.h"
#include "CStreamType.h"
#include "CStatusWindow.h"
#include "CXStringResources.h"
#include "CStringUtils.h"
#include "CTaskClasses.h"

#if __dest_os == __mac_os || __dest_os == __mac_os_x

//#include <UProfiler.h>
#elif __dest_os == __win32_os

#include <WIN_LStream.h>
#include <WIN_LMemFileStream.h>
#include "StValueChanger.h"

#elif __dest_os == __linux_os

#include "UNX_LStream.h"
#include "UNX_LMemFileStream.h"
#include "StValueChanger.h"

#endif

#include "ctrbuf.h"
#include "partrefbuf.h"

#include <cstdio>
#include <cstdlib>
#include <memory>
#include <strstream>
#include <typeinfo>

#pragma mark -

// C O N S T R U C T I O N / D E S T R U C T I O N  M E T H O D S

// Default constructor

CIMAPClient::CIMAPClient(CMboxProtocol* owner)
	: CMboxClient(owner)
{
	// Create the TCP stream
	mStream = new CTCPStream;

	// Init instance variables
	InitIMAPClient();

}

// Copy constructor
CIMAPClient::CIMAPClient(const CIMAPClient& copy, CMboxProtocol* owner)
	: CMboxClient(copy, owner)
{
	// Stream will be copied by parent constructor

	// Init instance variables
	InitIMAPClient();
}

CIMAPClient::~CIMAPClient()
{
	mCurrentWD = NULL;
	mProcessMessage = NULL;
	mProcessText = NULL;
	mCatenateParts = NULL;
	mThreadResults = NULL;
}

void CIMAPClient::InitIMAPClient()
{
	// Init instance variables
	mVersion = eIMAP2bis;
	mAuthEmptyData = "=";

	mFindingHier = false;
	mFindingSubs = false;
	mCurrentWD = NULL;
	mMboxNew = 0;
	mInPostProcess = false;
	mMboxUpdate = false;
	mMboxReset = false;
	mMboxReload = false;
	mDummyFiles = false;

	mProcessMessage = NULL;
	mProcessText = NULL;
	mCatenateParts = NULL;

	mLogType = CLog::eLogIMAP;

	mHasNamespace = false;
	mHasUIDPlus = false;
	mHasUnselect = false;
	mHasIdle = false;
	mHasBinary = false;
	mRetryBinary = false;
	mIdleState = eIdleOff;
	mInternalDates = NULL;
	mFetchNum = 0;
	mIdleStartTime = 0;
	mIdleTag[0] = 0;
	mHasSort = false;
	mHasSortDisplay = false;
	mHasESort = false;
	mHasContextSearch = false;
	mHasContextSort = false;
	mHasWithin = false;
	mHasThreadSubject = false;
	mHasThreadReferences = false;
	mHasID = false;
	mHasMove = false;
	mHasESearch = false;
	mHasFuzzySearch = false;
	mHasListExtended = false;
	mHasListStatus = false;
	mHasStatusSize = false;
	mHasSaveDate = false;
	mHasSearchRes = false;
	mSearchSaved = false;
	mSortDollarBroken = false;
	mSearchCount = 0;
	mSearchMin = 0;
	mSearchMax = 0;
	mListStatusDone = false;
	mMailboxIds = NULL;
	mHasMultiAppend = false;
	mHasSpecialUse = false;
	mHasReplace = false;
	mHasCompress = false;
	mHasEnable = false;
	mHasCondstore = false;
	mHasQResync = false;
	mHasIMAP4rev2 = false;
	mHasAppendLimit = false;
	mHasLanguage = false;
	mHasI18NLevel1 = false;
	mHasI18NLevel2 = false;
	mHasUTF8Accept = false;
	mHasUTF8Only = false;
	mUTF8Accepted = false;
	mHasObjectId = false;
	mHasNotify = false;
	mNotifyActive = false;
	mNotifyMessages = false;
	mHasUrlAuth = false;
	mHasUrlAuthBinary = false;
	mHasUrlPartial = false;
	mHasCatenate = false;
	mMultiAppending = false;
	mBodyDepth = 0;
	mMultiAppendCount = 0;
	mMultiAppendMbox = NULL;
	mThreadResults = NULL;
	mGenUrlAuthResults = NULL;
	mUrlFetchResults = NULL;

} // CIMAPClient::CIMAPClient

// Create duplicate, empty connection
CINETClient* CIMAPClient::CloneConnection()
{
	// Copy construct this
	return new CIMAPClient(*this);

} // CIMAPClient::CloneConnection

// Get default port
tcp_port CIMAPClient::GetDefaultPort()
{
	// TCP/IP-based sub-classes must deal with this
	if ((GetMboxOwner()->GetAccount()->GetTLSType() == CINETAccount::eSSL) ||
		(GetMboxOwner()->GetAccount()->GetTLSType() == CINETAccount::eSSLv3))
		return cIMAPServerPort_SSL;
	else
		return cIMAPServerPort;
}

#pragma mark ____________________________Protocol

// Initialise capability flags to empty set
void CIMAPClient::_InitCapability()
{
	mVersion = eIMAP2bis;

	GetMboxOwner()->SetHasACL(false);
	GetMboxOwner()->SetHasQuota(false);

	mAsyncLiteral = false;
	mAsyncLiteralLimit = 0;
	mHasNamespace = false;
	mHasUIDPlus = false;
	mHasUnselect = false;
	mHasIdle = false;
	mHasBinary = false;
	mRetryBinary = false;
	mIdleState = eIdleOff;
	mIdleStartTime = 0;
	mIdleTag[0] = 0;
	mHasSort = false;
	mHasSortDisplay = false;
	mHasESort = false;
	mHasContextSearch = false;
	mHasContextSort = false;
	mHasWithin = false;
	mHasThreadSubject = false;
	mHasThreadReferences = false;
	mHasID = false;
	mHasMove = false;
	mHasESearch = false;
	mHasFuzzySearch = false;
	mHasListExtended = false;
	mHasListStatus = false;
	mHasStatusSize = false;
	mHasSaveDate = false;
	mHasSearchRes = false;
	mHasMultiAppend = false;
	mHasSpecialUse = false;
	mHasReplace = false;
	mHasCompress = false;
	mHasEnable = false;
	mHasCondstore = false;
	mHasQResync = false;
	mHasIMAP4rev2 = false;
	mHasAppendLimit = false;
	mHasLanguage = false;
	mHasI18NLevel1 = false;
	mHasI18NLevel2 = false;
	mHasUTF8Accept = false;
	mHasUTF8Only = false;
	mUTF8Accepted = false;
	mHasObjectId = false;
	mHasNotify = false;
	mNotifyActive = false;
	mNotifyMessages = false;
	mHasUrlAuth = false;
	mHasUrlAuthBinary = false;
	mHasUrlPartial = false;
	mHasCatenate = false;
	mActiveLanguage.clear();
	mActiveComparator.clear();
	mSearchSaved = false;
	mSortDollarBroken = false;
	mSavedSearchResults.clear();
	mContextTag.clear();
	mMultiAppending = false;
	mMultiAppendCount = 0;
	mMultiAppendUIDs.clear();
	mMultiAppendMbox = NULL;

	mAuthLoginAllowed = false;
	mAuthPlainAllowed = false;
	mAuthAnonAllowed = false;
	mSTARTTLSAllowed = false;

	mCapability = cdstring::null_str;
}

// Check version of server
void CIMAPClient::_ProcessCapability()
{
	// Detect IMAP4REV2 advertisement (RFC 9051)
	mHasIMAP4rev2 = mLastResponse.CheckUntagged(cIMAP4REV2, true);
	bool hasRev1 = mLastResponse.CheckUntagged(cIMAP4REV1, true);

	// Process response to look for versions (in decreasing version order to get the latest)
	if (mHasIMAP4rev2 && !hasRev1)
	{
		// Pure rev2 server — rev2 behavior active without ENABLE
		mVersion = eIMAP4rev2;
		GetMboxOwner()->SetType(cType_IMAP4rev2);
		GetMboxOwner()->SetHasDisconnected(true);
	}
	else if (hasRev1)
	{
		// Rev1 (possibly also rev2 — ENABLE needed to upgrade)
		mVersion = eIMAP4rev1;
		GetMboxOwner()->SetType(cType_IMAP4rev1);
		GetMboxOwner()->SetHasDisconnected(true);
	}
	else if (mLastResponse.CheckUntagged(cIMAP4, true))
	{
		mVersion = eIMAP4;
		GetMboxOwner()->SetType(cType_IMAP4);
		GetMboxOwner()->SetHasDisconnected(true);
	}
	else
	{
		mVersion = eIMAP2bis;
		GetMboxOwner()->SetType(cType_IMAP2bis);
		GetMboxOwner()->SetHasDisconnected(false);
	}

	// Look for other capabilities
	GetMboxOwner()->SetHasACL(mLastResponse.CheckUntagged(cIMAP_ACL, true));
	GetMboxOwner()->SetHasQuota(mLastResponse.CheckUntagged(cIMAP_QUOTA, true) ||
								   mLastResponse.CheckUntagged(cIMAP_QUOTA_RES, true));
	if (mLastResponse.CheckUntagged(cIMAP_LITERAL_PLUS, true))
	{
		mAsyncLiteral = true;
		mAsyncLiteralLimit = 0;
	}
	else if (mLastResponse.CheckUntagged(cIMAP_LITERAL_MINUS, true))
	{
		mAsyncLiteral = true;
		mAsyncLiteralLimit = 4096;
	}
	mLoginAllowed = !mLastResponse.CheckUntagged(cIMAP_LOGINDISABLED, true);
	mHasNamespace = mLastResponse.CheckUntagged(cIMAP_NAMESPACE, true);
	mHasUIDPlus = mLastResponse.CheckUntagged(cIMAP_UIDPLUS, true);
	mHasUnselect = mLastResponse.CheckUntagged(cIMAP_UNSELECT, true);
	mHasIdle = mLastResponse.CheckUntagged(cIMAP_IDLE, true);
	mHasBinary = mLastResponse.CheckUntagged(cIMAP_BINARY, true);
	mHasSort = mLastResponse.CheckUntagged(cIMAP_SORT, true);
	mHasSortDisplay = mLastResponse.CheckUntagged(cIMAP_SORT_DISPLAY, true);
	mHasESort = mLastResponse.CheckUntagged(cIMAP_ESORT, true);
	mHasContextSearch = mLastResponse.CheckUntagged(cIMAP_CONTEXT_SEARCH, true);
	mHasContextSort = mLastResponse.CheckUntagged(cIMAP_CONTEXT_SORT, true);
	mHasWithin = mLastResponse.CheckUntagged(cIMAP_WITHIN, true);
	mHasThreadSubject = mLastResponse.CheckUntagged(cIMAP_THREAD_SUBJECT, true);
	mHasThreadReferences = mLastResponse.CheckUntagged(cIMAP_THREAD_REFERENCES, true);
	mHasID = mLastResponse.CheckUntagged(cIMAP_ID, true);
	mHasMove = mLastResponse.CheckUntagged(cIMAP_MOVE, true);
	mHasESearch = mLastResponse.CheckUntagged(cIMAP_ESEARCH, true);
	mHasFuzzySearch = mLastResponse.CheckUntagged(cIMAP_SEARCH_FUZZY, true);
	mHasListExtended = mLastResponse.CheckUntagged(cIMAP_LIST_EXTENDED, true);
	mHasListStatus = mLastResponse.CheckUntagged(cIMAP_LIST_STATUS, true);
	mHasStatusSize = mLastResponse.CheckUntagged(cIMAP_STATUS_SIZE, true);
	mHasSaveDate = mLastResponse.CheckUntagged(cIMAP_SAVEDATE, true);
	mHasSearchRes = mLastResponse.CheckUntagged(cIMAP_SEARCHRES, true);
	mHasMultiAppend = mLastResponse.CheckUntagged(cIMAP_MULTIAPPEND, true);
	mHasSpecialUse = mLastResponse.CheckUntagged(cIMAP_SPECIAL_USE, true);
	mHasReplace = mLastResponse.CheckUntagged(cIMAP_REPLACE, true);
	mHasCompress = mLastResponse.CheckUntagged(cIMAP_COMPRESS, true);
	mHasEnable = mLastResponse.CheckUntagged(cIMAP_ENABLE, true);
	mHasCondstore = mLastResponse.CheckUntagged(cIMAP_CONDSTORE, true);
	mHasQResync = mLastResponse.CheckUntagged(cIMAP_QRESYNC, true);
	mHasLanguage = mLastResponse.CheckUntagged(cIMAP_LANGUAGE, true);
	mHasI18NLevel2 = mLastResponse.CheckUntagged(cIMAP_I18NLEVEL2, true);
	mHasI18NLevel1 = mHasI18NLevel2 || mLastResponse.CheckUntagged(cIMAP_I18NLEVEL1, true);
	mHasUTF8Only = mLastResponse.CheckUntagged(cIMAP_UTF8_ONLY, true);
	mHasUTF8Accept = mHasUTF8Only || mLastResponse.CheckUntagged(cIMAP_UTF8_ACCEPT, true);
	mHasObjectId = mLastResponse.CheckUntagged(cIMAP_OBJECTID, true);
	mHasNotify = mLastResponse.CheckUntagged(cIMAP_NOTIFY, true);
	mHasUrlAuth = mLastResponse.CheckUntagged(cIMAP_URLAUTH, true);
	mHasUrlAuthBinary = mLastResponse.CheckUntagged(cIMAP_URLAUTH_BINARY, true);
	mHasUrlPartial = mLastResponse.CheckUntagged(cIMAP_URL_PARTIAL, true);
	mHasCatenate = mLastResponse.CheckUntagged(cIMAP_CATENATE, true);

	// APPENDLIMIT (RFC 7889) — "APPENDLIMIT=nnn" or bare "APPENDLIMIT"
	{
		const cdstring& cap = mLastResponse.GetUntagged(cIMAP_APPENDLIMIT);
		mHasAppendLimit = !cap.empty();
		if (mHasAppendLimit)
		{
			const char* p = ::strstrnocase(cap, cIMAP_APPENDLIMIT);
			if (p)
			{
				p += ::strlen(cIMAP_APPENDLIMIT);
				if (*p == '=')
				{
					uint64_t limit = ::strtoull(p + 1, NULL, 10);
					GetMboxOwner()->SetAppendLimit(limit);

					// Same for all mailboxes - some servers refuse to give it for each one
					mHasAppendLimit = false;
				}
			}
		}
	}

	mAuthLoginAllowed = mLastResponse.CheckUntagged(cIMAP_AUTHLOGIN, true);
	mAuthPlainAllowed = mLastResponse.CheckUntagged(cIMAP_AUTHPLAIN, true);
	mAuthAnonAllowed = mLastResponse.CheckUntagged(cIMAP_AUTHANON, true);
	mSTARTTLSAllowed = mLastResponse.CheckUntagged(cSTARTTLS, true);
	mAuthInitialClientData = mLastResponse.CheckUntagged(cIMAP_SASL_IR, true);

	// RFC 9051 Appendix E.2: Pure rev2 servers may not explicitly list
	// folded-in extensions — set capability flags defensively
	if (mVersion == eIMAP4rev2)
		SetRev2FoldedInCapabilities();
}

// Set capability flags for extensions folded into IMAP4rev2 (RFC 9051 Appendix E.2)
void CIMAPClient::SetRev2FoldedInCapabilities()
{
	mHasEnable = true;
	mHasNamespace = true;
	mHasUnselect = true;
	mHasUIDPlus = true;
	mHasESearch = true;
	mHasSearchRes = true;
	mHasIdle = true;
	mAuthInitialClientData = true;
	mHasListExtended = true;
	mHasListStatus = true;
	mHasMove = true;
	if (!mAsyncLiteral)
	{
		mAsyncLiteral = true;
		mAsyncLiteralLimit = 4096;
	}
}

// Handle failed capability response
void CIMAPClient::_NoCapability()
{
	// Default to only protocol that does not have CAPABILITY
	mVersion = eIMAP2bis;
} // CIMAPClient::_NoCapability

// Handle failed capability response
void CIMAPClient::_PreProcess()
{
	// Clear mailbox change
	mMboxNew = 0;
	mMboxUpdate = false;
	mMboxReset = false;
	mMboxReload = false;

} // CIMAPClient::_PreProcess

// Post-process command responses
void CIMAPClient::_PostProcess()
{
	if (mLastResponse.CheckUntagged(cUIDVALIDITY))
	{
		const cdstring& uidv_txt = mLastResponse.GetUntagged(cUIDVALIDITY);

		const char* p = ::strstrnocase(uidv_txt, cUIDVALIDITY);
		if (p)
		{
			p += ::strlen(cUIDVALIDITY);
			unsigned long uidv = ::strtoul(p, NULL, 10);
			if (GetCurrentMbox())
				GetCurrentMbox()->SetUIDValidity(uidv);

			// RFC 5182: UIDVALIDITY change resets search result variable
			mSearchSaved = false;
			mSavedSearchResults.clear();
		}
	}

	if (mLastResponse.CheckUntagged(cMAILBOXID))
	{
		const cdstring& mbid_txt = mLastResponse.GetUntagged(cMAILBOXID);
		const char* p = ::strstrnocase(mbid_txt, cMAILBOXID);
		if (p && GetCurrentMbox())
		{
			cdstring id = IMAPGetMailboxId(p + ::strlen(cMAILBOXID));
			if (!id.empty())
				GetCurrentMbox()->SetMailboxId(id);
		}
	}

	if (mLastResponse.CheckUntagged(cUIDNEXT))
	{
		const cdstring& uidn_txt = mLastResponse.GetUntagged(cUIDNEXT);

		const char* p = ::strstrnocase(uidn_txt, cUIDNEXT);
		if (p)
		{
			p += ::strlen(cUIDNEXT);
			unsigned long uidn = ::strtoul(p, NULL, 10);
			if (GetCurrentMbox())
				GetCurrentMbox()->SetUIDNext(uidn);
		}
	}

	if (mLastResponse.CheckUntagged(cSTATUS_HIGHESTMODSEQ))
	{
		const cdstring& hm_txt = mLastResponse.GetUntagged(cSTATUS_HIGHESTMODSEQ);

		const char* p = ::strstrnocase(hm_txt, cSTATUS_HIGHESTMODSEQ);
		if (p)
		{
			p += ::strlen(cSTATUS_HIGHESTMODSEQ);
			uint64_t hm = ::strtoull(p, NULL, 10);
			if (GetCurrentMbox())
				GetCurrentMbox()->SetHighestModSeq(hm);
		}
	}

	// Server no longer updates the results of the search (RFC 5267)
	if (mLastResponse.CheckUntagged(cNOUPDATE))
	{
		const cdstring& tag_txt = mLastResponse.GetUntagged(cNOUPDATE);

		const char* p = ::strstrnocase(tag_txt, cNOUPDATE);
		if (p)
		{
			p += ::strlen(cNOUPDATE);
			if (!mContextTag.empty() && (::strncmp(p, mContextTag.c_str(), mContextTag.length()) == 0) &&
				(p[mContextTag.length()] == '"'))
				mContextTag.clear();
		}
	}

	if (mLastResponse.CheckUntagged(cNOMODSEQ))
	{
		if (GetCurrentMbox())
			GetCurrentMbox()->SetHighestModSeq(0);
	}

	// [CLOSED] — previously selected mailbox was implicitly closed
	// by this SELECT/EXAMINE (RFC 7162 §3.2.11). Mulberry handles
	// this via SetCurrentMbox clearing mCurrent_mbox before SELECT,
	// so no explicit action is taken on the [CLOSED] response code.

	// [UIDNOTSTICKY] — mailbox does not support persistent UIDs (RFC 9051 §7.1)
	if (mLastResponse.CheckUntagged(cUIDNOTSTICKY))
	{
		if (GetCurrentMbox())
			GetCurrentMbox()->SetFlags(NMbox::eUIDNoSticky);
	}

	if (mLastResponse.CheckUntagged(cUNSEEN))
	{
		// Don't do this - now do a SEARCH on mailbox open to get the same info
		// New method relies on first unseen NOT being set before the intial search
#if 0
		// Only bother if user wants Unseen only to represent 'new' messages
		if (CPreferences::sPrefs->mUnseenNew.GetValue() && !CPreferences::sPrefs->mRecentNew.GetValue())
		{
			const cdstring& uneen_txt = mLastResponse.GetUntagged(cUNSEEN);

			const char* p = ::strstrnocase(uneen_txt, cUNSEEN);
			if (p)
			{
				p += ::strlen(cUNSEEN);
				unsigned long unseen = ::strtoul(p, NULL, 10);
				if (GetCurrentMbox() &&
					(unseen <= GetCurrentMbox()->GetNumberFound()))	// Add sanity check to cope with ASIP beta bug
					GetCurrentMbox()->SetFirstNew(unseen);
			}
		}
#endif
	}

	if (mLastResponse.CheckUntagged(cPERMANENTFLAGS))
	{
		const cdstring& flags_txt = mLastResponse.GetUntagged(cPERMANENTFLAGS);

		char* txt = ::strstrnocase(flags_txt, cPERMANENTFLAGS);
		if (txt)
		{
			txt += ::strlen(cPERMANENTFLAGS);

			NMessage::EFlags new_flags = NMessage::eNone;

			// Look for bracket
			char* p = ::strmatchbra(&txt);
			if (!p)
			{
				CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
				throw CINETException(CINETException::err_BadParse);
			}

			while(p && *p)
			{

				// Look for all posibilities
				if (CheckStrAdv(&p,cFLAGRECENT))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eRecent);

				else if (CheckStrAdv(&p,cFLAGANSWERED))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eAnswered);

				else if (CheckStrAdv(&p,cFLAGFLAGGED))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eFlagged);

				else if (CheckStrAdv(&p,cFLAGDELETED))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eDeleted);

				else if (CheckStrAdv(&p,cFLAGSEEN))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eSeen);

				else if (CheckStrAdv(&p,cFLAGDRAFT))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eDraft);

				else if (CheckStrAdv(&p,cFLAGMDNSENT))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eMDNSent);

				else if (CheckStrAdv(&p,cFLAGFORWARDED))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eForwarded);

				else if (CheckStrAdv(&p,cFLAGIMPORTANT))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eImportant);

				else if (CheckStrAdv(&p,cFLAGJUNK))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eJunk);

				else if (CheckStrAdv(&p,cFLAGNOTJUNK))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eNotJunk);

				else if (CheckStrAdv(&p,cFLAGPHISHING))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::ePhishing);

				else if (CheckStrAdv(&p,cFLAGSUBMITPENDING))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eSubmitPending);

				else if (CheckStrAdv(&p,cFLAGSUBMITTED))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eSubmitted);

				else if (CheckStrAdv(&p,cFLAGKEYWORDS))
					new_flags = static_cast<NMessage::EFlags>(new_flags | NMessage::eLabels | NMessage::eMDNSent | NMessage::eForwarded | NMessage::eImportant | NMessage::eJunk | NMessage::eNotJunk | NMessage::ePhishing | NMessage::eSubmitPending | NMessage::eSubmitted);

				else
				{
					// Unknown flag - ignore
					while(*p == ' ') p++;
					p = ::strpbrk(p,SPACE);
				}
			}
			if (GetCurrentMbox())
				GetCurrentMbox()->SetAllowedFlags(new_flags);
		}
	}

	// Save last response/new message count while doing an update
	CINETClientResponse save_response = mLastResponse;
	unsigned long new_msgs = mMboxNew;

	// Do any GUI update of mailbox
	if (mMboxReload && (GetCurrentMbox() != NULL))
	{

		// Signal update about to occur
		CMailControl::MboxAbouttoUpdate(GetCurrentMbox());

		// Renumber and resort after change
		GetCurrentMbox()->RenumberMessages();
		//GetCurrentMbox()->LoadMessages();		<-- Done in UpdateMbox
		
		{
			// Prevent re-entrant calls to MboxReset etc during the caching process
			StValueChanger<bool> _preserve(mInPostProcess, true);
			GetMboxOwner()->UpdateMbox(GetCurrentMbox());
		}

		// Do filtering before doing other updates so that messages that are
		// filtered can be accounted for before the other checks are done
		if (new_msgs && !GetCurrentMbox()->IsBeingOpened())
			CMailControl::MboxNewMessages(GetCurrentMbox(), new_msgs);

		if (!mInPostProcess)
			CMailControl::MboxReset(GetCurrentMbox());
	}

	// Do any GUI update of mailbox
	else if (!mInPostProcess && (GetCurrentMbox() != NULL))
	{
		// Do filtering before doing other updates so that messages that are
		// filtered can be accounted for before the other checks are done
		if (new_msgs && !GetCurrentMbox()->IsBeingOpened())
			CMailControl::MboxNewMessages(GetCurrentMbox(), new_msgs);

		if (mMboxReset)
			CMailControl::MboxReset(GetCurrentMbox());
		else if (mMboxUpdate)
			CMailControl::MboxUpdate(GetCurrentMbox());
	}

	// Recover last response/new message count
	mLastResponse = save_response;
	mMboxNew = new_msgs;

	// RFC 5465 §5.8: NOTIFICATIONOVERFLOW means server disabled NOTIFY
	if (mNotifyActive && mLastResponse.CheckUntagged(cNOTIFICATIONOVERFLOW, false))
		mNotifyActive = false;

} // CIMAPClient::_PostProcess

// Handle failed capability response
void CIMAPClient::_ParseResponse(char** txt,
							CINETClientResponse* response)
{
	IMAPParseResponse(txt, response);
} // CIMAPClient::_ParseResponse

#pragma mark ____________________________Mailboxes

// Create a new mbox
void CIMAPClient::_CreateMbox(CMbox* mbox)
{
	SendCreate(mbox->GetName(), mbox->IsDirectory(), mbox->GetDirDelim());

	// RFC 8474: parse MAILBOXID from tagged OK response
	if (mHasObjectId && mLastResponse.FindTagged(cSTATUS_MAILBOXID))
	{
		cdstring temp = mLastResponse.GetTagged();
		const char* p = ::strstrnocase(temp.c_str(), cSTATUS_MAILBOXID);
		if (p)
		{
			cdstring id = IMAPGetMailboxId(p + ::strlen(cSTATUS_MAILBOXID));
			if (!id.empty())
				mbox->SetMailboxId(id);
		}
	}

} // CIMAPClient::_CreateMbox

// Do explicit list of mailbox
bool CIMAPClient::_TestMbox(CMbox* mbox)
{
	// Unset flag to stop adding subscribed flag
	mFindingSubs = false;
	InitItemCtr();

	// Get the WD
	mCurrentWD = NULL;
	cdstring wd = mbox->GetName();
	EncodeMailboxName(wd);

	// Depends on server version
	INETStartSend("Status::IMAP::FindingAll", "Error::IMAP::OSErrFindAll", "Error::IMAP::NoBadFindAll");
	switch(mVersion)
	{
	case eIMAP2bis:
	default:
		{
			// Send FIND ALL.MAILBOX "xxx" message to server
			INETSendString(cFINDALLMAILBOXES);
			INETSendString(cSpace);
			INETSendString(wd, eQueueProcess);
			break;
		}

	case eIMAP4:
	case eIMAP4rev2:
	case eIMAP4rev1:
		{
			// Get start spec
			cdstring list_spec = "\"\"";

			// Send LIST "" "xxx" message to server
			INETSendString(cLIST);
			INETSendString(cSpace);
			INETSendString(list_spec);
			INETSendString(cSpace);
			INETSendString(wd, eQueueProcess);
			break;
		}
	}
	INETFinishSend();
	
	return true;
}

// Rebuild cache
void CIMAPClient::_RebuildMbox(CMbox* mbox)
{
	// IMAP does nothing
}

// Do open mailbox
void CIMAPClient::_OpenMbox(CMbox* mbox)
{
	// This does nothing - mailbox is really opened when it is selected
	// This routine is useful for local mailboxes on disks

} // CIMAPClient::_OpenMbox

// Do close mailbox
void CIMAPClient::_CloseMbox(CMbox* mbox)
{
	// This does nothing - mailbox is never closed
	// This routine is useful for local mailboxes on disks

} // CIMAPClient::_CloseMbox

// Do Selection
void CIMAPClient::_SelectMbox(CMbox* mbox, bool examine)
{
	for (int attempt = 0; attempt < 2; attempt++)
	{
		try
		{
			// Get full name
			cdstring wd_name = mbox->GetName();
			EncodeMailboxName(wd_name);

			// Updates of search results stop with SELECT/EXAMINE (RFC 5267)
			mContextTag.clear();

			// Server reports this again for each SELECT/EXAMINE
			mbox->SetFlags(NMbox::eUIDNoSticky, false);

			// Issue SELECT/EXAMINE call — suppress error dialog so we can
			// offer to create the mailbox if it was deleted by another client
			INETStartSend("Status::IMAP::Selecting", "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect", mbox->GetName(), false);
			INETSendString(examine ? cEXAMINE : cSELECT, eQueueNoFlags, false);
			INETSendString(cSpace, eQueueNoFlags, false);
			INETSendString(wd_name, eQueueProcess, false);

			// QRESYNC SELECT parameter (RFC 7162 §3.2.5)
			if (mHasQResync &&
				mbox->GetHighestModSeq() > 0 &&
				mbox->GetUIDValidity() > 0)
			{
				// QRESYNC parameter implicitly activates CONDSTORE
				cdstring qresync = " (QRESYNC (";
				qresync += cdstring(mbox->GetUIDValidity());
				qresync += " ";

				char modseq_buf[32];
				::snprintf(modseq_buf, sizeof(modseq_buf), "%llu",
					(unsigned long long)mbox->GetHighestModSeq());
				qresync += modseq_buf;

				// Include known UIDs so server only reports relevant changes
				if (mbox->IsFullOpen())
				{
					CSequence known_uids;
					CSequence seq_set;
					CMessage* msg = NULL;
					for(unsigned long i = 1; (msg = mbox->GetMessage(i)) != NULL; i++)
					{
						if (msg->GetUID() > 0)
						{
							known_uids.push_back(msg->GetUID());
							seq_set.push_back(i);
						}
					}
					if (!known_uids.empty())
					{
						// UIDs must be in ascending order (RFC 7162 §3.2.5.2)
						std::sort(known_uids.begin(), known_uids.end());
						qresync += " ";
						qresync += known_uids.GetSequenceText();

						// Message sequence match data (§3.2.5.2)
						if (!seq_set.empty())
						{
							qresync += " (";
							qresync += seq_set.GetSequenceText();
							qresync += " ";
							qresync += known_uids.GetSequenceText();
							qresync += ")";
						}
					}
				}

				qresync += "))";
				INETSendString(qresync, eQueueNoFlags, false);
			}
			else if (mHasCondstore)
			{
				// CONDSTORE parameter (RFC 7162 §3.1.8)
				INETSendString(" (CONDSTORE)", eQueueNoFlags, false);
			}

			INETFinishSend(false);

			// SEARCHRES variable resets on SELECT/EXAMINE (RFC 5182)
			mSearchSaved = false;
			mSavedSearchResults.clear();

			// IDLE state resets on new SELECT/EXAMINE
			mIdleState = eIdleOff;

			// Can select - set flag
			mbox->SetFlags(NMbox::eError, false);

			// Check Read/Write status from OK response text
			if (mLastResponse.FindTagged(cREAD_WRITE))
				mbox->SetFlags(NMbox::eReadOnly, false);
			else if (mLastResponse.FindTagged(cREAD_ONLY))
				mbox->SetFlags(NMbox::eReadOnly, true);
			else
				mbox->SetFlags(NMbox::eReadOnly, false);

			// URLMECH (RFC 4467) — available URL authorization mechanisms
			if (mHasUrlAuth)
				IMAPParseUrlMech();

			return;
		}
		catch (CINETException& ex)
		{
			CLOG_LOGCATCH(CINETException&);

			if (attempt == 0 && HandleSelectCreate(mbox))
				continue;

			INETHandleError(ex, "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect");
			mbox->SetFlags(NMbox::eError);
			CLOG_LOGRETHROW;
			throw;
		}
		catch (std::exception& ex)
		{
			CLOG_LOGCATCH(std::exception&);

			INETHandleError(ex, "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect");
			mbox->SetFlags(NMbox::eError);
			CLOG_LOGRETHROW;
			throw;
		}
		catch (...)
		{
			CLOG_LOGCATCH(...);

			mbox->SetFlags(NMbox::eError);
			CLOG_LOGRETHROW;
			throw;
		}
	}

} // CIMAPClient::_SelectMbox

// Deselect mbox
void CIMAPClient::_Deselect(CMbox* mbox)
{
	// Updates of search results stop when the mailbox is deselected (RFC 5267)
	mContextTag.clear();

	// This will only be required if the mailbox is already selected
	try
	{
		// Get full name
		cdstring wd_name = mbox->GetName();
		EncodeMailboxName(wd_name);

		// Use UNSELECT if supported
		if (mHasUnselect)
		{
			INETStartSend("Status::IMAP::Selecting", "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect", mbox->GetName(), false);
			INETSendString(cUNSELECT, eQueueNoFlags, false);
			INETFinishSend(false);
		}
		else
		{
			// Do EXPUNGE/CLOSE

			// See if already read-only
			if (!mbox->IsReadOnly())
			{
				// Send EXAMINE message to server to force read-only
				INETStartSend("Status::IMAP::Selecting", "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect", mbox->GetName(), false);
				INETSendString(cEXAMINE, eQueueNoFlags, false);
				INETSendString(cSpace, eQueueNoFlags, false);
				INETSendString(wd_name, eQueueProcess, false);
				INETFinishSend(false);
			}

			// Send CLOSE message to server
			if (mVersion != eIMAP2bis)
			{
				INETStartSend("Status::IMAP::Selecting", "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect", mbox->GetName(), false);
				INETSendString(cCLOSE, eQueueNoFlags, false);
				INETFinishSend(false);
			}
		}
	}
	catch(CINETException& /*ex*/)
	{
		CLOG_LOGCATCH(CINETException&);

		// Do nothing...expecting NO response
	}
	catch (std::exception& ex)
	{
		CLOG_LOGCATCH(CNetworkException&);

		// Handle error
		INETHandleError(ex, "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect");

		CLOG_LOGRETHROW;
		throw;
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		// Handle error
		CINETException iex(CINETException::err_INETUnknown);
		INETHandleError(iex, "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect");

		CLOG_LOGRETHROW;
		throw;
	}

} // CIMAPClient::_Deselect

cdstring CIMAPClient::BuildStatusAttributes() const
{
	cdstring atts = "MESSAGES";
	if (mVersion < eIMAP4rev2)
		atts += " RECENT";
	atts += " UNSEEN UIDVALIDITY UIDNEXT";
	if (mVersion >= eIMAP4rev2)
		atts += " DELETED";
	if (mHasStatusSize)
		atts += " SIZE";
	if (mHasCondstore)
		atts += " HIGHESTMODSEQ";
	if (mHasAppendLimit)
		atts += " APPENDLIMIT";

	// NB MAILBOXID is asked for on its own as Cyrus IMAP 3.12 returns garbage when it is combined with others
	return atts;
}

void CIMAPClient::_BatchStatusCheck()
{
	mListStatusDone = false;

	// Server reports every change
	if (mNotifyActive && mNotifyMessages)
	{
		mListStatusDone = true;
		return;
	}

	// RFC 5465: re-establish NOTIFY after NOTIFICATIONOVERFLOW
	// NB Changes until now were not reported so go on with the check
	if (mHasNotify && !mNotifyActive)
	{
		ExitIdleIfActive();
		_Notify();
	}

	if (!mHasListExtended || !mHasListStatus)
		return;

	// Discard list for LIST responses — we only want the STATUS data
	CMboxList discard(GetMboxOwner());
	StValueChanger<CMboxList*> _wd(mCurrentWD, &discard);
	StValueChanger<bool> _subs(mFindingSubs, false);
	StValueChanger<CMbox*> _target(mTargetMbox, (CMbox*) NULL);

	InitItemCtr();

	INETStartSend("Status::IMAP::Checking", "Error::IMAP::OSErrCheck", "Error::IMAP::NoBadCheck");
	INETSendString(cLIST);
	INETSendString(" (SUBSCRIBED) \"\" \"");
	INETSendString(cWILDCARD);
	INETSendString("\" RETURN (STATUS (");
	INETSendString(BuildStatusAttributes());
	INETSendString("))");
	INETFinishSend();

	mListStatusDone = true;
}

// Get IDs of mailboxes that exist
bool CIMAPClient::_FetchMailboxIds(const cdstrvect& names, cdstrmap& ids)
{
	// Discard list for LIST responses - we only want the STATUS data
	CMboxList discard(GetMboxOwner());
	StValueChanger<CMboxList*> _wd(mCurrentWD, &discard);
	StValueChanger<bool> _subs(mFindingSubs, false);
	StValueChanger<cdstrmap*> _ids(mMailboxIds, &ids);

	try
	{
		INETStartSend("Status::IMAP::Checking", "Error::IMAP::OSErrCheck", "Error::IMAP::NoBadCheck", cdstring::null_str, false);
		INETSendString(cLIST, eQueueNoFlags, false);
		INETSendString(" \"\" ", eQueueNoFlags, false);
		if (names.empty())
		{
			INETSendString("\"", eQueueNoFlags, false);
			INETSendString(cWILDCARD, eQueueNoFlags, false);
			INETSendString("\"", eQueueNoFlags, false);
		}
		else
		{
			INETSendString("(", eQueueNoFlags, false);
			for(cdstrvect::const_iterator iter = names.begin(); iter != names.end(); iter++)
			{
				if (iter != names.begin())
					INETSendString(cSpace, eQueueNoFlags, false);
				cdstring wd_name = *iter;
				EncodeMailboxName(wd_name);
				INETSendString(wd_name, eQueueProcess, false);
			}
			INETSendString(")", eQueueNoFlags, false);
		}
		INETSendString(" RETURN (STATUS (MAILBOXID))", eQueueNoFlags, false);
		INETFinishSend(false);
	}
	catch(CINETException& /*ex*/)
	{
		CLOG_LOGCATCH(CINETException&);

		// Only used to follow renamed mailboxes - a NO or BAD response is not a failure
		return false;
	}
	catch (std::exception& ex)
	{
		CLOG_LOGCATCH(std::exception&);

		// Handle error
		INETHandleError(ex, "Error::IMAP::OSErrCheck", "Error::IMAP::NoBadCheck");

		CLOG_LOGRETHROW;
		throw;
	}

	return true;
}

// Check mbox
void CIMAPClient::_CheckMbox(CMbox* mbox, bool fast)
{
	// New mailcheck scheme:
	// If selected do NOOP
	// If not selected use version specific method:
	// IMAP2bis: SELECT
	// IMAP4: EXAMINE
	// IMAP4rev1: STATUS

	if (GetCurrentMbox() == mbox)
	{
		// Send NOOP message to server
		INETStartSend("Status::IMAP::Checking", "Error::IMAP::OSErrCheck", "Error::IMAP::NoBadCheck", mbox->GetName());
		INETSendString(cNOOP);
		INETFinishSend();
	}
	else
	{
		// Depends on server version
		switch(mVersion)
		{
		case eIMAP2bis:
		case eIMAP4:
		default:
			// Make it current without update using EXAMINE
			GetMboxOwner()->SetCurrentMbox(mbox, false, true);
			break;

		case eIMAP4rev2:
		case eIMAP4rev1:
			// Skip if LIST-STATUS already provided status data;
			// only for subscribed mailboxes since the batch
			// uses LIST (SUBSCRIBED)
			if (mListStatusDone && mbox->HasStatus() && mbox->IsSubscribed() && mbox->GetUIDValidity())
				break;
			try
			{
				// Cache actionable mailbox
				StValueChanger<CMbox*> _change(mTargetMbox, mbox);

				// Get full name
				cdstring wd_name = mbox->GetName();
				EncodeMailboxName(wd_name);

				// Send STATUS message to server
				INETStartSend("Status::IMAP::Checking", "Error::IMAP::OSErrCheck", "Error::IMAP::NoBadCheck", mbox->GetName());
				INETSendString(cSTATUS);
				INETSendString(cSpace);
				INETSendString(wd_name, eQueueProcess);
				INETSendString(cSpace);
				INETSendString("(");
				INETSendString(BuildStatusAttributes());
				INETSendString(")");
				INETFinishSend();
			}
			catch(CINETException& /*ex*/)
			{
				CLOG_LOGCATCH(CINETException&);

				// Cannot select - set flag
				mbox->SetFlags(NMbox::eError);

				CLOG_LOGRETHROW;
				throw;
			}

			// Can select - set flag
			mbox->SetFlags(NMbox::eError, false);
			break;
		}
	}

} // CIMAPClient::_CheckMbox

// Clear (EXPUNGE) current mbox
bool CIMAPClient::_ExpungeMbox(bool closing)
{
	// Send EXPUNGE or CLOSE message to server
	bool did_close = false;
	INETStartSend("Status::IMAP::Expunging", "Error::IMAP::OSErrExpunge", "Error::IMAP::NoBadExpunge", GetCurrentMbox()->GetName());
	if (closing && (mVersion != eIMAP2bis))
	{
		INETSendString(cCLOSE);
		did_close = true;
	}
	else
		INETSendString(cEXPUNGE);
	INETFinishSend();

	// QRESYNC: EXPUNGE/UID EXPUNGE tagged OK includes [HIGHESTMODSEQ]
	// (RFC 7162 §3.2.7/§3.2.9). CLOSE MUST NOT include it (§3.2.8).
	if (!did_close)
		UpdateHighestModSeq();

	return did_close;

} // CIMAPClient::_ExpungeMbox

// Delete mbox
void CIMAPClient::_DeleteMbox(CMbox* mbox)
{
	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);

	// Send DELETE message to server
	INETStartSend("Status::IMAP::DeletingMbox", "Error::IMAP::OSErrDelete", "Error::IMAP::NoBadDelete", mbox->GetName());
	INETSendString(cIMAP_DELETE);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETFinishSend();

} // CIMAPClient::_DeleteMbox

// Rename mbox
void CIMAPClient::_RenameMbox(CMbox* mbox_old, const char* mbox_new)
{
	// Get full names
	cdstring wd_name_old = mbox_old->GetName();
	EncodeMailboxName(wd_name_old);

	cdstring wd_name_new = mbox_new;
	EncodeMailboxName(wd_name_new);

	// Send RENAME message to server
	INETStartSend("Status::IMAP::Renaming", "Error::IMAP::OSErrRename", "Error::IMAP::NoBadRename", mbox_old->GetName());
	INETSendString(cRENAME);
	INETSendString(cSpace);
	INETSendString(wd_name_old, eQueueProcess);
	INETSendString(cSpace);
	INETSendString(wd_name_new, eQueueProcess);
	INETFinishSend();

} // CIMAPClient::_RenameMbox

// Subscribe mbox
void CIMAPClient::_SubscribeMbox(CMbox* mbox)
{
	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);

	// Send SUBSCRIBE MAILBOX message to server
	INETStartSend("Status::IMAP::Subscribing", "Error::IMAP::OSErrSubscribe", "Error::IMAP::NoBadSubscribe", mbox->GetName());
	INETSendString((mVersion == eIMAP2bis) ? cSUBSCRIBEMBOX : cSUBSCRIBEMBOX4);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETFinishSend();

} // CIMAPClient::_SubscribeMbox

// Unsubscribe mbox
void CIMAPClient::_UnsubscribeMbox(CMbox* mbox)
{
	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);

	// Send UNSUBSCRIBE MAILBOX message to server
	INETStartSend("Status::IMAP::Unsubscribing", "Error::IMAP::OSErrUnsubscribe", "Error::IMAP::NoBadUnsubscribe", mbox->GetName());
	INETSendString((mVersion == eIMAP2bis) ? cUNSUBSCRIBEMBOX : cUNSUBSCRIBEMBOX4);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETFinishSend();

} // CIMAPClient::_UnsubscribeMbox

// Get namespace
void CIMAPClient::_Namespace(CMboxProtocol::SNamespace* names)
{
	// Only bother if extension supported
	if (!mHasNamespace)
		return;

	mNamespace = names;

	try
	{
		// Issue command
		INETStartSend("Status::IMAP::Namespace", "Error::IMAP::OSErrFindAll", "Error::IMAP::NoBadFindAll");
		INETSendString(cNAMESPACE);
		INETFinishSend();

		// Clean up
		mNamespace = NULL;
	}
	catch(...)
	{
		CLOG_LOGCATCH(...);

		// Clean up and throw up
		mNamespace = NULL;
		CLOG_LOGRETHROW;
		throw;
	}
}

// Set up session extensions before authentication
void CIMAPClient::_PreAuthenticate()
{
	// A refused logon is explained in the user's language, too
	_Language();
}

// Set up session extensions after authentication
void CIMAPClient::_PostAuthenticate()
{
	// Enable compression before any bulk data transfer (RFC 4978)
	_Compress();

	// Send RFC 2971 ID command (IMAP only, for bug reports and statistics)
	_SendID();

	// Send RFC 5161 ENABLE command (IMAP only)
	_Enable();

	// Send RFC 5255 LANGUAGE and COMPARATOR commands (IMAP only)
	_Language();
	_Comparator();

	// Send RFC 5465 NOTIFY command (main connection only)
	if (!GetMboxOwner()->IsCloned())
		_Notify();
}

// Send RFC 2971 ID command to exchange client/server identification
void CIMAPClient::_SendID()
{
	// Only send if extension supported
	if (!mHasID)
		return;

	try
	{
		// Build ID parameter list with client information
		cdstring id_params = "(\"name\" \"Mulberry\" \"version\" \"";
		id_params += CPreferences::sPrefs->GetVersionText();
		id_params += "\" \"os\" \"";
#if __dest_os == __linux_os
		id_params += "Linux\"";
#elif __dest_os == __win32_os
		id_params += "Windows\"";
#elif __dest_os == __mac_os || __dest_os == __mac_os_x
		id_params += "MacOS\"";
#else
		id_params += "Unknown\"";
#endif
		id_params += " \"vendor\" \"Cyrus Daboo\")";

		// Issue ID command (response is parsed by IMAPParseID)
		INETStartSend("Status::IMAP::SendingID", "Error::IMAP::OSErrID", "Error::IMAP::NoBadID", cdstring::null_str, false);
		INETSendString(cIMAP_ID, eQueueNoFlags, false);
		INETSendString(cSpace, eQueueNoFlags, false);
		INETSendString(id_params, eQueueNoFlags, false);
		INETFinishSend(false);
	}
	catch(CINETException& ex)
	{
		CLOG_LOGCATCH(CINETException&);

		// Optional extension - a NO or BAD response is not a failure
		if ((ex.error() != CINETException::err_NoResponse) &&
			(ex.error() != CINETException::err_BadResponse))
		{
			// Throw up
			CLOG_LOGRETHROW;
			throw;
		}
	}
}

// Send COMPRESS DEFLATE command (RFC 4978)
void CIMAPClient::_Compress()
{
	if (!mHasCompress || mStream->IsCompressOn())
		return;

	try
	{
		INETStartSend("Status::IMAP::Compressing", "Error::IMAP::OSErrCompress", "Error::IMAP::NoBadCompress", cdstring::null_str, false);
		INETSendString(cCOMPRESS, eQueueNoFlags, false);
		INETFinishSend(false);

		mStream->CompressStart();
	}
	catch(CINETException& ex)
	{
		CLOG_LOGCATCH(CINETException&);

		// Optional extension - a NO or BAD response is not a failure
		if ((ex.error() != CINETException::err_NoResponse) &&
			(ex.error() != CINETException::err_BadResponse))
		{
			// Throw up
			CLOG_LOGRETHROW;
			throw;
		}
	}
}

// Parse RFC 2971 ID response
void CIMAPClient::IMAPParseID(char** txt)
{
	while(**txt == ' ') (*txt)++;

	// Check for NIL
	if (::strncmpnocase(*txt, "NIL", 3) == 0)
	{
		*txt += 3;
		return;
	}

	// Must be parenthesized list of key-value pairs
	char* p = ::strmatchbra(txt);
	if (!p)
		return;

	cdstring name;
	cdstring version;
	cdstring extra;

	while (p && *p)
	{
		while (*p == ' ') p++;
		if (!*p) break;

		// Get key
		char* key = ::strgetquotestr(&p);
		if (!key) break;

		while (*p == ' ') p++;

		// Get value (may be NIL)
		char* value = NULL;
		if (::strncmpnocase(p, "NIL", 3) == 0)
		{
			p += 3;
		}
		else
		{
			value = ::strgetquotestr(&p);
		}

		if (value)
		{
			if (::strcmpnocase(key, "name") == 0)
				name = value;
			else if (::strcmpnocase(key, "version") == 0)
				version = value;
			else
			{
				if (!extra.empty())
					extra += ", ";
				extra += key;
				extra += ": ";
				extra += value;
			}
		}
	}

	// Build display string
	mServerID = name;
	if (!version.empty())
	{
		if (!mServerID.empty())
			mServerID += " ";
		mServerID += version;
	}
	if (!extra.empty())
	{
		if (!mServerID.empty())
			mServerID += " (";
		mServerID += extra;
		if (!name.empty() || !version.empty())
			mServerID += ")";
	}
}

// Send ENABLE command (RFC 5161 / RFC 9051)
void CIMAPClient::_Enable()
{
	if (!mHasEnable)
		return;

	cdstring enable_args;

	// RFC 9051 Appendix A: When both rev1 and rev2 are advertised,
	// must ENABLE IMAP4rev2 to activate rev2 behavior
	if (mHasIMAP4rev2 && mVersion != eIMAP4rev2)
		enable_args = cIMAP4REV2;

	if (mHasQResync)
	{
		if (enable_args.length())
			enable_args += " ";
		enable_args += cIMAP_QRESYNC;
	}
	else if (mHasCondstore)
	{
		if (enable_args.length())
			enable_args += " ";
		enable_args += cIMAP_CONDSTORE;
	}

	// RFC 9755 §3/§7: ENABLE is always "UTF8=ACCEPT", never "UTF8=ONLY"
	if (mHasUTF8Accept)
	{
		if (enable_args.length())
			enable_args += " ";
		enable_args += cIMAP_UTF8_ACCEPT;
	}

	if (enable_args.empty())
		return;

	try
	{
		INETStartSend("Status::IMAP::Enabling", "Error::IMAP::OSErrEnable", "Error::IMAP::NoBadEnable", cdstring::null_str, false);
		INETSendString(cENABLE, eQueueNoFlags, false);
		INETSendString(cSpace, eQueueNoFlags, false);
		INETSendString(enable_args, eQueueNoFlags, false);
		INETFinishSend(false);
	}
	catch(CINETException& ex)
	{
		CLOG_LOGCATCH(CINETException&);

		// Optional extension - a NO or BAD response is not a failure
		if ((ex.error() != CINETException::err_NoResponse) &&
			(ex.error() != CINETException::err_BadResponse))
		{
			// Throw up
			CLOG_LOGRETHROW;
			throw;
		}
	}
}

// Get language of the user, e.g. "en" - empty if there is none such as with locale "C"
static cdstring GetUserLanguage(cdstring& country)
{
	cdstring locale = rsrc::CXStringResources::GetLocaleName();
	cdstring::size_type pos = locale.find_first_of('_');
	cdstring language = locale;
	country.clear();
	if (pos != cdstring::npos)
	{
		country = locale.c_str() + pos + 1;
		language.erase(pos);
	}

	if ((language.length() < 2) || (language.length() > 3) || !::isalpha((unsigned char) language[1]))
		language.clear();
	return language;
}

// Send RFC 5255 LANGUAGE command (ask for text in the user's language)
// NB Must be sent again after authentication, as that may add a security layer (§3.1)
void CIMAPClient::_Language()
{
	if (!mHasLanguage)
		return;

	cdstring country;
	cdstring language = GetUserLanguage(country);
	if (language.empty())
		return;

	try
	{
		INETStartSend("Status::IMAP::Language", "Error::IMAP::OSErrLanguage", "Error::IMAP::NoBadLanguage", cdstring::null_str, false);
		INETSendString(cLANGUAGE, eQueueNoFlags, false);
		if (!country.empty())
		{
			INETSendString(cSpace, eQueueNoFlags, false);
			INETSendString(language + "-" + country, eQueueNoFlags, false);
		}
		INETSendString(cSpace, eQueueNoFlags, false);
		INETSendString(language, eQueueNoFlags, false);
		INETFinishSend(false);
	}
	catch(CINETException& ex)
	{
		CLOG_LOGCATCH(CINETException&);

		// Optional extension - a NO or BAD response is not a failure
		if ((ex.error() != CINETException::err_NoResponse) &&
			(ex.error() != CINETException::err_BadResponse))
		{
			// Throw up
			CLOG_LOGRETHROW;
			throw;
		}
	}
}

// Send RFC 5255 COMPARATOR command (ask for sort order of the user's language)
void CIMAPClient::_Comparator()
{
	if (!mHasI18NLevel2)
		return;

	try
	{
		INETStartSend("Status::IMAP::Comparator", "Error::IMAP::OSErrComparator", "Error::IMAP::NoBadComparator", cdstring::null_str, false);
		INETSendString(cCOMPARATOR, eQueueNoFlags, false);

		cdstring country;
		cdstring language = GetUserLanguage(country);
		if (!language.empty())
		{
			INETSendString(" \"", eQueueNoFlags, false);
			INETSendString(language, eQueueNoFlags, false);
			INETSendString(";*\"", eQueueNoFlags, false);
		}

		// Otherwise the one that every server has
		INETSendString(" i;unicode-casemap", eQueueNoFlags, false);
		INETFinishSend(false);
	}
	catch(CINETException& ex)
	{
		CLOG_LOGCATCH(CINETException&);

		// Optional extension - a NO or BAD response is not a failure
		if ((ex.error() != CINETException::err_NoResponse) &&
			(ex.error() != CINETException::err_BadResponse))
		{
			// Throw up
			CLOG_LOGRETHROW;
			throw;
		}
	}
}

void CIMAPClient::_Notify()
{
	if (!mHasNotify)
		return;

	try
	{
		INETStartSend("Status::IMAP::Checking", "Error::IMAP::OSErrCheck", "Error::IMAP::NoBadCheck", cdstring::null_str, false);
		INETSendString(cNOTIFY, eQueueNoFlags, false);
		INETSendString(" SET"
			" (selected-delayed (MessageNew MessageExpunge FlagChange))"
			" (subscribed (MessageNew MessageExpunge FlagChange))"
			" (personal (MailboxName SubscriptionChange))", eQueueNoFlags, false);
		INETFinishSend(false);

		mNotifyActive = true;
		mNotifyMessages = true;
	}
	catch(CINETException& ex)
	{
		CLOG_LOGCATCH(CINETException&);

		// Only a NO or BAD response leaves the session usable
		if ((ex.error() != CINETException::err_NoResponse) &&
			(ex.error() != CINETException::err_BadResponse))
		{
			mNotifyActive = false;
			CLOG_LOGRETHROW;
			throw;
		}

		if (ex.error() != CINETException::err_NoResponse)
		{
			mNotifyActive = false;
			return;
		}

		// RFC 5465 §3.1: NO [BADEVENT (event ...)] — retry with supported subset
		const char* p = ::strstr(mLastResponse.tag_msg.c_str(), "[BADEVENT ");
		if (!p)
		{
			mNotifyActive = false;
			return;
		}
		p += 10;
		const char* end = ::strchr(p, ']');
		if (!end)
		{
			mNotifyActive = false;
			return;
		}

		cdstring supported(p, end - p);
		::strupper(supported);

		bool hasMessageNew = (::strstr(supported.c_str(), "MESSAGENEW") != NULL);
		bool hasMessageExpunge = (::strstr(supported.c_str(), "MESSAGEEXPUNGE") != NULL);
		bool hasFlagChange = (::strstr(supported.c_str(), "FLAGCHANGE") != NULL);
		bool hasMailboxName = (::strstr(supported.c_str(), "MAILBOXNAME") != NULL);
		bool hasSubscriptionChange = (::strstr(supported.c_str(), "SUBSCRIPTIONCHANGE") != NULL);

		// Enforce pairing rules (RFC 5465 §5)
		bool hasMsgPair = hasMessageNew && hasMessageExpunge;
		if (hasFlagChange && !hasMsgPair)
			hasFlagChange = false;

		cdstring retry;
		if (hasMsgPair)
		{
			cdstring msg_events = "MessageNew MessageExpunge";
			if (hasFlagChange)
				msg_events += " FlagChange";
			retry += " (selected-delayed (";
			retry += msg_events;
			retry += ")) (subscribed (";
			retry += msg_events;
			retry += "))";
		}
		if (hasMailboxName || hasSubscriptionChange)
		{
			retry += " (personal (";
			if (hasMailboxName)
				retry += "MailboxName";
			if (hasMailboxName && hasSubscriptionChange)
				retry += " ";
			if (hasSubscriptionChange)
				retry += "SubscriptionChange";
			retry += "))";
		}

		if (retry.empty())
		{
			mNotifyActive = false;
			return;
		}

		try
		{
			INETStartSend("Status::IMAP::Checking", "Error::IMAP::OSErrCheck", "Error::IMAP::NoBadCheck", cdstring::null_str, false);
			INETSendString(cNOTIFY, eQueueNoFlags, false);
			INETSendString(" SET", eQueueNoFlags, false);
			INETSendString(retry, eQueueNoFlags, false);
			INETFinishSend(false);

			mNotifyActive = true;
			mNotifyMessages = hasMsgPair;
		}
		catch(CINETException& retry_ex)
		{
			CLOG_LOGCATCH(CINETException&);

			mNotifyActive = false;

			// Only a NO or BAD response leaves the session usable
			if ((retry_ex.error() != CINETException::err_NoResponse) &&
				(retry_ex.error() != CINETException::err_BadResponse))
			{
				CLOG_LOGRETHROW;
				throw;
			}
		}
	}
}

// RFC 9755: Encode mailbox name for wire — UTF-8 when accepted, modified UTF-7 otherwise
void CIMAPClient::EncodeMailboxName(cdstring& name)
{
	if (mVersion < eIMAP4rev1)
		return;
	if (mUTF8Accepted || mVersion >= eIMAP4rev2)
		return;
	name.ToModifiedUTF7(true);
}

// returns bool: true if name was replaced by a new string
bool CIMAPClient::DecodeMailboxName(char*& name, bool dispose)
{
	if (!name || (mVersion < eIMAP4rev1))
		return false;
	if (mUTF8Accepted || mVersion >= eIMAP4rev2)
		return false;
	char* decoded = cdstring::FromModifiedUTF7(name, true);
	if (!decoded)
		return false;
	if (dispose)
		delete[] name;
	name = decoded;
	return true;
}

// RFC 9755 §3: Allow UTF-8 in quoted strings when UTF8=ACCEPT is enabled
int CIMAPClient::ProcessString(cdstring& str)
{
	if (!mUTF8Accepted)
		return CINETClient::ProcessString(str);

	bool quote = false;
	bool literal = false;

	const char* p = str.c_str();
	while (*p && !literal)
	{
		unsigned char c = (unsigned char)*p++;
		if (c >= 128)
		{
			quote = true;
		}
		else
		{
			switch (cINETChar[c])
			{
			case 0:
				break;
			case 1:
			case 2:
				quote = true;
				break;
			case 3:
				literal = true;
				break;
			}
		}
	}

	if (literal)
		return str.length();

	if (quote || str.empty())
		str.quote(true, true);

	return 0;
}

// Find all subscribed mboxes
void CIMAPClient::_FindAllSubsMbox(CMboxList* mboxes)
{
	// Set flag to add subscribed flag to mailboxes found
	mFindingSubs = true;
	StValueChanger<CMboxList*> _wd(mCurrentWD, mboxes);
	InitItemCtr();

	// Depends on server version
	INETStartSend("Status::IMAP::FindingAllSubs", "Error::IMAP::OSErrFindAll", "Error::IMAP::NoBadFindAll");
	switch(mVersion)
	{
	case eIMAP2bis:
	default:
		// Send FIND MAILBOX * message to server
		INETSendString(cFINDMAILBOXES);
		break;

	case eIMAP4:
	case eIMAP4rev2:
	case eIMAP4rev1:
		if (mHasListExtended && mVersion >= eIMAP4rev1)
		{
			// Use LIST (SUBSCRIBED) instead of LSUB (RFC 5258)
			INETSendString(cLIST);
			INETSendString(" (SUBSCRIBED) \"\" \"");
			INETSendString(cWILDCARD);
			INETSendString("\"");

			// Add RETURN options
			cdstring return_opts = "CHILDREN";
			if (mHasListStatus)
			{
				return_opts += " STATUS (";
				return_opts += BuildStatusAttributes();
				return_opts += ")";
			}
			if (mHasSpecialUse)
				return_opts += " SPECIAL-USE";
			INETSendString(" RETURN (");
			INETSendString(return_opts);
			INETSendString(")");
		}
		else
		{
			cdstring lsub_spec;
			lsub_spec = "\"\" \"";
			lsub_spec += cWILDCARD;
			lsub_spec += '\"';

			// Send LSUB "" "*" message to server
			INETSendString(cLSUB);
			INETSendString(cSpace);
			INETSendString(lsub_spec);
		}
		break;
	}
	INETFinishSend();

} // CIMAPClient::_FindAllSubsMbox

// Find all mboxes
void CIMAPClient::_FindAllMbox(CMboxList* mboxes)
{
	// Unset flag to stop adding subscribed flag
	mFindingSubs = false;
	InitItemCtr();

	// Get the WD (NULL => do hierarchy character descovery)
	StValueChanger<CMboxList*> _wd(mCurrentWD, mboxes);
	cdstring wd = (mboxes ? mboxes->GetRoot() : cdstring::null_str);
	EncodeMailboxName(wd);

	// Turn on/off flag for hierarchy delimiter search
	StValueChanger<bool> _delimiter(mFindingHier, mboxes == NULL);

	// Depends on server version
	INETStartSend("Status::IMAP::FindingAll", "Error::IMAP::OSErrFindAll", "Error::IMAP::NoBadFindAll");
	switch(mVersion)
	{
	case eIMAP2bis:
	default:
		{
			// Convert % to *
			{
				char* p = wd.c_str_mod();
				while(*p)
				{
					if (*p == '%')
						*p = '*';
					p++;
				}
			}

			// Send FIND ALL.MAILBOX "xxx" message to server
			INETSendString(cFINDALLMAILBOXES);
			INETSendString(cSpace);
			INETSendString(wd, eQueueProcess);
			break;
		}

	case eIMAP4:
	case eIMAP4rev2:
	case eIMAP4rev1:
		{
			// Get start spec
			cdstring list_spec = "\"\"";

			// Send LIST "" "xxx" message to server
			INETSendString(cLIST);
			INETSendString(cSpace);
			INETSendString(list_spec);
			INETSendString(cSpace);
			INETSendString(wd, eQueueProcess);

			// RETURN options require LIST-EXTENDED (RFC 5258)
			// NB Hierarchy character is only given without them
			if (mHasListExtended && !mFindingHier)
			{
				cdstring return_opts = "CHILDREN";
				if (mHasListStatus)
				{
					return_opts += " STATUS (";
					return_opts += BuildStatusAttributes();
					return_opts += ")";
				}
				if (mHasSpecialUse)
					return_opts += " SPECIAL-USE";
				INETSendString(" RETURN (");
				INETSendString(return_opts);
				INETSendString(")");
			}
			break;
		}
	}
	INETFinishSend();

} // CIMAPClient::_FindAllMbox

// Find only special-use mailboxes (RFC 6154)
void CIMAPClient::_FindSpecialUseMbox(CMboxList* mboxes)
{
	if (!mHasSpecialUse || !mHasListExtended)
		return;

	mFindingSubs = false;
	StValueChanger<CMboxList*> _wd(mCurrentWD, mboxes);
	InitItemCtr();

	INETStartSend("Status::IMAP::FindingAll", "Error::IMAP::OSErrFindAll", "Error::IMAP::NoBadFindAll");
	INETSendString(cLIST);
	INETSendString(" (SPECIAL-USE) \"\" \"");
	INETSendString(cWILDCARD);
	INETSendString("\"");
	INETFinishSend();
}

// Start multiple append (RFC 3502)
void CIMAPClient::_StartAppend(CMbox* mbox)
{
	if (!mHasMultiAppend)
		return;

	mMultiAppending = true;
	mMultiAppendCount = 0;
	mMultiAppendUIDs.clear();
	mMultiAppendMbox = mbox;
}

// Stop multiple append (RFC 3502)
void CIMAPClient::_StopAppend(CMbox* mbox)
{
	if (!mMultiAppending)
		return;

	// Reset state first so cleanup works even on exception
	mMultiAppending = false;
	CMbox* append_mbox = mMultiAppendMbox;
	mMultiAppendMbox = NULL;

	unsigned long append_count = mMultiAppendCount;
	if (append_count == 0)
		return;

	mMultiAppendCount = 0;

	// Read the final tagged response
	try
	{
		INETFinishSend();
	}
	catch (CINETException& ex)
	{
		CLOG_LOGCATCH(CINETException&);

		if (HandleCopyCreate(append_mbox))
		{
			CLOG_LOGTHROW(CINETException, CINETException::err_TryCreateRetry);
			throw CINETException(CINETException::err_TryCreateRetry);
		}

		CLOG_LOGRETHROW;
		throw;
	}

	// Get the UIDs of all messages (RFC 4315 + RFC 3502)
	GetAppendUIDs(append_mbox, append_count, mMultiAppendUIDs);
}

// Get UIDs of appended messages from the response (RFC 4315)
void CIMAPClient::GetAppendUIDs(const CMbox* mbox, unsigned long count, ulvector& uids)
{
	uids.clear();

	// May be an untagged one sent before an old message is expunged (RFC 8508)
	bool tagged = mLastResponse.FindTagged(cAPPENDUID);
	if (!tagged && !mLastResponse.CheckUntagged(cAPPENDUID))
		return;

	cdstring temp = tagged ? mLastResponse.GetTagged() : mLastResponse.GetUntagged(cAPPENDUID);
	char* p = ::strstrnocase(temp.c_str(), cAPPENDUID);
	if (!p)
		return;
	p += ::strlen(cAPPENDUID);

	// Accept UIDs unless cached UIDValidity
	// positively contradicts the response
	unsigned long uidv = ::strtoul(p, &p, 10);
	if (mbox->HasStatus() && (mbox->GetUIDValidity() != 0) && (mbox->GetUIDValidity() != uidv))
		return;

	// Parse uid-set: comma-separated values or ranges
	while(uids.size() < count)
	{
		while((*p == ' ') || (*p == ','))
			p++;
		if (!isdigit((unsigned char)*p))
			break;

		unsigned long uid1 = ::strtoul(p, &p, 10);
		unsigned long uid2 = uid1;
		if (*p == ':')
			uid2 = ::strtoul(++p, &p, 10);
		for(unsigned long uid = uid1; (uid <= uid2) && (uids.size() < count); uid++)
			uids.push_back(uid);
	}
}

// Take new mod-sequence from the tagged response (RFC 7162)
void CIMAPClient::UpdateHighestModSeq()
{
	if (!mHasQResync || !GetCurrentMbox())
		return;

	const char* p = ::strstrnocase(mLastResponse.GetTagged(), cSTATUS_HIGHESTMODSEQ);
	if (p)
		GetCurrentMbox()->SetHighestModSeq(::strtoull(p + ::strlen(cSTATUS_HIGHESTMODSEQ), NULL, 10));
}

// Build flags string for APPEND
void CIMAPClient::BuildAppendFlags(CMessage* theMsg, cdstring& flags)
{
	if (mVersion < eIMAP4)
		return;

	flags += '(';
	bool added = false;
	if (theMsg->IsAnswered())
	{
		flags += cFLAGANSWERED;
		added = true;
	}
	if (theMsg->IsFlagged())
	{
		if (added) flags += SPACE;
		flags += cFLAGFLAGGED;
		added = true;
	}
	if (theMsg->IsDeleted())
	{
		if (added) flags += SPACE;
		flags += cFLAGDELETED;
		added = true;
	}
	if (!theMsg->IsUnseen())
	{
		if (added) flags += SPACE;
		flags += cFLAGSEEN;
		added = true;
	}
	if (theMsg->IsDraft())
	{
		if (added) flags += SPACE;
		flags += cFLAGDRAFT;
		added = true;
	}
	if (theMsg->IsMDNSent())
	{
		if (added) flags += SPACE;
		flags += cFLAGMDNSENT;
		added = true;
	}
	if (theMsg->IsForwarded())
	{
		if (added) flags += SPACE;
		flags += cFLAGFORWARDED;
		added = true;
	}
	if (theMsg->IsImportant())
	{
		if (added) flags += SPACE;
		flags += cFLAGIMPORTANT;
		added = true;
	}
	if (theMsg->IsJunk())
	{
		if (added) flags += SPACE;
		flags += cFLAGJUNK;
		added = true;
	}
	if (theMsg->IsNotJunk())
	{
		if (added) flags += SPACE;
		flags += cFLAGNOTJUNK;
		added = true;
	}
	if (theMsg->IsPhishing())
	{
		if (added) flags += SPACE;
		flags += cFLAGPHISHING;
		added = true;
	}
	if (theMsg->IsSubmitPending())
	{
		if (added) flags += SPACE;
		flags += cFLAGSUBMITPENDING;
		added = true;
	}
	if (theMsg->IsSubmitted())
	{
		if (added) flags += SPACE;
		flags += cFLAGSUBMITTED;
		added = true;
	}
	for(unsigned long i = 0; i < NMessage::eMaxLabels; i++)
	{
		if (theMsg->HasLabel(i))
		{
			if (added) flags += SPACE;
			flags += CPreferences::sPrefs->mIMAPLabels.GetValue()[i];
			added = true;
		}
	}

	// Only add if flags specified
	if (added)
		flags += ")";
	else
		flags = cdstring::null_str;
}

// Build INTERNALDATE string for APPEND
void CIMAPClient::BuildAppendDate(CMessage* theMsg, cdstring& internaldate)
{
	if (mVersion < eIMAP4)
		return;

	if (theMsg->GetInternalDate())
	{
		internaldate = "\"";
		internaldate += CRFC822::GetIMAPDate(theMsg->GetInternalDate(), theMsg->GetInternalZone());
		internaldate += "\"";
	}
}

// Check APPENDLIMIT before sending (RFC 7889)
void CIMAPClient::CheckAppendLimit(CMbox* mbox)
{
	uint64_t append_limit = mbox->GetAppendLimit();
	if (append_limit == UINT64_MAX)
		append_limit = GetMboxOwner()->GetAppendLimit();
	if (append_limit != UINT64_MAX)
	{
		unsigned long msg_size = 0;
		if (!mCatenateParts)
			msg_size = GetManualLiteralLength();
		else
		{
			for(SCatenatePartList::const_iterator iter = mCatenateParts->begin(); iter != mCatenateParts->end(); iter++)
				msg_size += (*iter).mSize;
		}
		if ((append_limit == 0) || ((uint64_t)msg_size > append_limit))
		{
			mProcessMessage = NULL;

			// Tell user as if server had refused it
			mLastResponse.tag_msg = rsrc::GetString((append_limit == 0) ? "Error::IMAP::NoAppend" : "Error::IMAP::MessageTooBig");
			if (append_limit != 0)
				mLastResponse.tag_msg += cdstring(msg_size);
			CINETException ex(CINETException::err_NoResponse);
			INETDisplayError(ex, "Error::IMAP::OSErrAppend", "Error::IMAP::NoBadAppend");
			CLOG_LOGTHROW(CINETException, CINETException::err_NoResponse);
			throw ex;
		}
	}
}

// Buffer that divides a message into text and URLs (RFC 4469)
class catenatebuf : public partrefbuf
{
public:
	catenatebuf(const CMboxProtocol* proto, SCatenatePartList& parts)
		: mProtocol(proto), mParts(parts) {}

	virtual bool AddPart(const CMessage* msg, const CAttachment* attach);
	void AddText();

private:
	const CMboxProtocol*	mProtocol;
	SCatenatePartList&		mParts;
};

// Refer to part if this server has it
bool catenatebuf::AddPart(const CMessage* msg, const CAttachment* attach)
{
	unsigned long size = attach ? attach->GetSize() : msg->GetSize();

	// Embedded messages are parts of the message in the mailbox
	if (!attach && msg->IsSubMessage())
		attach = msg->GetBody()->GetParent();
	while(msg->IsSubMessage())
		msg = msg->GetOwner();

	// Data may be held here, e.g. when it was decrypted
	const CMbox* mbox = msg->GetMbox();
	if (!mbox || !size || !msg->GetUID() || !mbox->GetUIDValidity() ||
		(mbox->GetProtocol()->GetAccount() != mProtocol->GetAccount()) ||
		(attach && (typeid(*attach) != typeid(CAttachment))))
		return false;

	CIMAPUrl url;
	url.SetMailbox(mbox->GetName());
	url.SetUIDValidity(mbox->GetUIDValidity());
	url.SetUID(msg->GetUID());
	if (attach)
	{
		cdstring section;
		attach->GetPartNumber(section);
		url.SetSection(section);
	}

	AddText();
	SCatenatePart part;
	part.mIsUrl = true;
	part.mData = url.ToRelativeUrl();
	part.mSize = size;
	mParts.push_back(part);
	return true;
}

// Add what was written since the last part
void catenatebuf::AddText()
{
	std::string text = str();
	if (text.empty())
		return;

	SCatenatePart part;
	part.mIsUrl = false;
	part.mData.assign(text.data(), text.length());
	part.mSize = text.length();
	mParts.push_back(part);
	str("");
}

// Get the pieces of a message, with URLs for parts this server already has (RFC 4469)
void CIMAPClient::_GetCatenateParts(CMessage* theMsg, SCatenatePartList& parts)
{
	parts.clear();

	// Complete messages in mailboxes are copied by other means
	if (!mHasCatenate || mDummyFiles || theMsg->GetMbox())
		return;

	catenatebuf buf(GetMboxOwner(), parts);
	std::ostream out(&buf);

	// Make sure right line endings are used
	costream stream_out(&out, eEndl_CRLF);
	theMsg->WriteToStream(stream_out, false, NULL, true);

	// Send all of it as one literal if there is nothing to refer to
	if (!parts.empty())
		buf.AddText();
}

// Send flags, date, and literal for one message in an APPEND command
void CIMAPClient::SendAppendMessage(CMessage* theMsg, const cdstring& flags, const cdstring& internaldate)
{
	INETSendString(cSpace, eQueueNoFlags);
	if (flags.length())
	{
		INETSendString(flags, eQueueNoFlags);
		INETSendString(cSpace, eQueueNoFlags);
	}
	if (internaldate.length())
	{
		INETSendString(internaldate, eQueueNoFlags);
		INETSendString(cSpace, eQueueNoFlags);
	}
	mProcessMessage = theMsg;
	if (!mCatenateParts)
		INETSendString(NULL, eQueueManualLiteral);
	else
	{
		INETSendString(cIMAP_CATENATE, eQueueNoFlags);
		const char* separator = " (";
		for(SCatenatePartList::const_iterator iter = mCatenateParts->begin(); iter != mCatenateParts->end(); iter++)
		{
			INETSendString(separator, eQueueNoFlags);
			if ((*iter).mIsUrl)
			{
				INETSendString("URL \"", eQueueNoFlags);
				INETSendString((*iter).mData, eQueueNoFlags);
				INETSendString("\"", eQueueNoFlags);
			}
			else
			{
				INETSendString("TEXT ", eQueueNoFlags);
				StValueChanger<const cdstring*> _text(mProcessText, &(*iter).mData);
				INETSendString(NULL, eQueueManualLiteral);
			}
			separator = cSpace;
		}
		INETSendString(")", eQueueNoFlags);
	}
}

// Append to mbox
void CIMAPClient::_AppendMbox(CMbox* mbox, CMessage* theMsg, unsigned long& new_uid, bool dummy_files)
{
	new_uid = 0;
	mDummyFiles = dummy_files;

	// Mailbox the message is copied from
	const CMbox* from = theMsg->GetMbox();

	// Build flags and date strings
	cdstring flags;
	cdstring internaldate;
	BuildAppendFlags(theMsg, flags);
	BuildAppendDate(theMsg, internaldate);

	// See if server can use parts it already has
	SCatenatePartList parts;
	if (!mMultiAppending)
		_GetCatenateParts(theMsg, parts);
	StValueChanger<const SCatenatePartList*> _parts(mCatenateParts, parts.empty() ? NULL : &parts);

	// Check APPENDLIMIT (RFC 7889) before sending
	mProcessMessage = theMsg;
	CheckAppendLimit(mbox);

	if (mMultiAppending)
	{
		// MULTIAPPEND mode (RFC 3502)
		cdstring wd_name = mbox->GetName();
		EncodeMailboxName(wd_name);

		if (mMultiAppendCount == 0)
		{
			// First message: send command prefix
			INETStartSend("Status::IMAP::Appending", "Error::IMAP::OSErrAppend", "Error::IMAP::NoBadAppend", mbox->GetName());
			INETSendString(cAPPEND, eQueueNoFlags);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(wd_name, eQueueProcess);
		}

		// Send this message's flags, date, and literal
		SendAppendMessage(theMsg, flags, internaldate);
		mMultiAppendCount++;
		mProcessMessage = NULL;
	}
	else
	{
		// Single APPEND mode (original behavior)
		// Need to repeat this operation if it fails but connection is recovered
		unsigned long repeat = 2;
		while(repeat--)
		{
			try
			{
				cdstring wd_name = mbox->GetName();
				EncodeMailboxName(wd_name);

				// Send APPEND message to server
				INETStartSend("Status::IMAP::Appending", "Error::IMAP::OSErrAppend", "Error::IMAP::NoBadAppend", mbox->GetName());
				INETSendString(cAPPEND, eQueueNoFlags);
				INETSendString(cSpace, eQueueNoFlags);
				INETSendString(wd_name, eQueueProcess);
				SendAppendMessage(theMsg, flags, internaldate);
				INETFinishSend();

				ulvector uids;
				GetAppendUIDs(mbox, 1, uids);
				if (!uids.empty())
					new_uid = uids.front();

				mProcessMessage = NULL;

				// Set count to zero to indicate success
				repeat = 0;
			}
			catch (CINETException& ex)
			{
				CLOG_LOGCATCH(CINETException&);
				if (repeat && HandleCopyCreate(mbox))
					continue;
				if (HandleCatenateRefused())
				{
					repeat++;
					continue;
				}
				CLOG_LOGRETHROW;
				throw;
			}
			catch(CNetworkException& ex)
			{
				CLOG_LOGCATCH(CNetworkException&);

				// If it didn't recover the connection or no more loops throw out of here
				// otherwise we will go through the loop one more time
				// Recovery of the mailbox the message is in may have deleted it
				if (!ex.reconnected() || !repeat || (from && !from->GetMessageIndex(theMsg)))
				{
					CLOG_LOGRETHROW;
					throw;
				}
			}
		}
	}

} // CIMAPClient::_AppendMbox

// Atomic message replacement (RFC 8508)
void CIMAPClient::_ReplaceMessage(unsigned long old_uid, CMbox* mbox, CMessage* theMsg, unsigned long& new_uid, bool dummy_files)
{
	mDummyFiles = dummy_files;

	// See if server can use parts it already has
	SCatenatePartList parts;
	_GetCatenateParts(theMsg, parts);
	StValueChanger<const SCatenatePartList*> _parts(mCatenateParts, parts.empty() ? NULL : &parts);

	unsigned long repeat = 2;
	while(repeat--)
	{
		try
		{
			new_uid = 0;

			cdstring flags;
			cdstring internaldate;
			BuildAppendFlags(theMsg, flags);
			BuildAppendDate(theMsg, internaldate);

			mProcessMessage = theMsg;
			CheckAppendLimit(mbox);

			cdstring wd_name = mbox->GetName();
			EncodeMailboxName(wd_name);

			// Send UID REPLACE <uid> <mailbox> [flags] [date] {literal}
			INETStartSend("Status::IMAP::Appending", "Error::IMAP::OSErrAppend", "Error::IMAP::NoBadAppend", mbox->GetName());
			INETSendString(cUIDREPLACE, eQueueNoFlags);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(cdstring(old_uid), eQueueNoFlags);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(wd_name, eQueueProcess);
			SendAppendMessage(theMsg, flags, internaldate);
			INETFinishSend();

			ulvector uids;
			GetAppendUIDs(mbox, 1, uids);
			if (!uids.empty())
				new_uid = uids.front();

			// REPLACE implies UID EXPUNGE of old message — update
			// HIGHESTMODSEQ from tagged OK (RFC 8508 + RFC 7162)
			UpdateHighestModSeq();

			mProcessMessage = NULL;
			repeat = 0;
		}
		catch (CINETException& ex)
		{
			CLOG_LOGCATCH(CINETException&);
			if (repeat && HandleCopyCreate(mbox))
				continue;
			if (HandleCatenateRefused())
			{
				repeat++;
				continue;
			}
			CLOG_LOGRETHROW;
			throw;
		}
		catch(CNetworkException& ex)
		{
			CLOG_LOGCATCH(CNetworkException&);

			if (!ex.reconnected() || !repeat)
			{
				CLOG_LOGRETHROW;
				throw;
			}
		}
	}
}

// Search messages on the server
void CIMAPClient::_SearchMbox(const CSearchItem* spec, ulvector* results, bool uids, bool save, bool update)
{
	// IMAP2bis can't do UID SEARCH
	if (uids && (mVersion == eIMAP2bis))
		return;

	// Save previous state for BAD response restoration (RFC 5182:
	// BAD must not change the variable; NO sets it to empty)
	bool prevSearchSaved = mSearchSaved;
	ulvector prevSavedResults;
	if (save && mHasSearchRes)
		prevSavedResults = mSavedSearchResults;

	// Replace what the server cannot do
	std::unique_ptr<CSearchItem> resolved;
	bool numbers = false;
	spec = ResolveSearchItem(spec, resolved, numbers);

	// Server reports changes to the results using message numbers (RFC 5267)
	bool context_update = update && mHasContextSearch && !uids && !numbers;

	// Set results pointer
	StValueChanger<ulvector*> change(mCurrentResults, results);

	try
	{
		// Clear saved search state before issuing new SAVE search.
		// If SAVE fails (NO response), the variable must be empty (RFC 5182).
		// Non-SAVE searches must not touch the saved state.
		if (save && mHasSearchRes)
		{
			mSearchSaved = false;
			mSavedSearchResults.clear();
		}

		// Issue SEARCH call
		INETStartSend("Status::IMAP::Searching", "Error::IMAP::OSErrSearch", "Error::IMAP::NoBadSearch", GetCurrentMbox()->GetName());
		INETSendString(uids ? cUIDSEARCH : cSEARCH);
		if (context_update)
		{
			mContextTag = mTag;
			INETSendString((save && mHasSearchRes) ? cRETURN_UPDATE_SAVE_ALL : cRETURN_UPDATE_ALL);
		}
		else if (mHasESearch)
			INETSendString((save && mHasSearchRes) ? cRETURN_SAVE_ALL : cRETURN_ALL);

		// Parse out search hierarchy!
		AddSearchItem(spec);
		INETFinishSend();

		// Store saved search results for $ substitution
		if (save && mHasSearchRes && results)
		{
			mSavedSearchResults = *results;
			std::sort(mSavedSearchResults.begin(), mSavedSearchResults.end());
			mSearchSaved = true;
		}
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		// Clean up and throw up
		if (context_update)
			mContextTag.clear();

		// RFC 5182: BAD must not change the search result variable
		if (save && mHasSearchRes && mLastResponse.code == cTagBAD)
		{
			mSearchSaved = prevSearchSaved;
			mSavedSearchResults = std::move(prevSavedResults);
		}

		// NOTSAVED: server could not save search results (RFC 9051 §6.4.4.3)
		if (save && mHasSearchRes && mLastResponse.FindTagged(cNOTSAVED))
		{
			mSearchSaved = false;
			mSavedSearchResults.clear();
		}

		CLOG_LOGRETHROW;
		throw;
	}

} // CIMAPClient::_SearchMbox

// Stop the server from updating the results of a search (RFC 5267)
void CIMAPClient::_CancelUpdate()
{
	// Drop anything the server still reports for it
	cdstring tag = mContextTag;
	mContextTag.clear();

	INETStartSend("Status::IMAP::Searching", "Error::IMAP::OSErrSearch", "Error::IMAP::NoBadSearch", GetCurrentMbox()->GetName());
	INETSendString(cCANCELUPDATE);
	INETSendString(cSpace);
	INETSendString("\"");
	INETSendString(tag);
	INETSendString("\"");
	INETFinishSend();
}

// Replace search items which the server does not support
const CSearchItem* CIMAPClient::ResolveSearchItem(const CSearchItem* spec, std::unique_ptr<CSearchItem>& resolved, bool& numbers)
{
	numbers = false;
	if (!spec || (mHasWithin && mHasSaveDate && mHasFuzzySearch))
		return spec;

	resolved.reset(new CSearchItem(*spec));
	resolved->ResolveUnsupported(mHasSaveDate, mHasFuzzySearch);

	// Server can only find days so look at the times of those messages here
	long within = mHasWithin ? 0 : resolved->GetWithin();
	if (within > 0)
	{
		time_t now = ::time(NULL);
		ulmap dates;
		FetchInternalDates(now - within, dates);
		resolved->ResolveWithin(dates, now);
		numbers = true;
	}

	return resolved.get();
}

// Get date received of messages that may be newer than the specified time
void CIMAPClient::FetchInternalDates(time_t since, ulmap& dates)
{
	// NB Server ignores the time zone so go back another day
	CSearchItem spec(CSearchItem::eSince, static_cast<unsigned long>(since - 24 * 60 * 60));
	ulvector nums;
	_SearchMbox(&spec, &nums, false, false, false);
	if (nums.empty())
		return;
	std::sort(nums.begin(), nums.end());

	StValueChanger<ulmap*> change(mInternalDates, &dates);

	CSequence sequence(nums);
	INETStartSend("Status::IMAP::Searching", "Error::IMAP::OSErrSearch", "Error::IMAP::NoBadSearch", GetCurrentMbox()->GetName());
	INETSendString(cFETCH);
	INETSendString(cSpace);
	INETSendString(sequence.GetSequenceText());
	INETSendString(cSpace);
	INETSendString("(");
	INETSendString(cINTERNALDATE);
	INETSendString(")");
	INETFinishSend();
}

// Add search item to command line
void CIMAPClient::AddSearchItem(const CSearchItem* spec, bool force_charset)
{
	cdstrboolvect items;
	if (spec)
		spec->GenerateItems(items);

	// RFC 9051: RECENT/NEW/OLD removed from SEARCH grammar in rev2
	if (mVersion >= eIMAP4rev2)
	{
		for(cdstrboolvect::iterator iter = items.begin(); iter != items.end(); iter++)
		{
			// Leave the user's own text alone
			if ((*iter).second)
				continue;

			if ((*iter).first == cSEARCH_RECENT || (*iter).first == cSEARCH_OLD)
				(*iter).first = cSEARCH_ALL;
			else if ((*iter).first == cSEARCH_NEW)
				(*iter).first = cSEARCH_UNSEEN;
		}
	}

	bool add_charset = false;

	for(cdstrboolvect::iterator iter = items.begin(); iter != items.end(); iter++)
	{
		// Check for non-US-ASCII
		const char* p = (*iter).first.c_str();

		// Check for any to be encoded
		while(!add_charset && *p)
		{
			if (!cUSASCIIChar[(unsigned char) *p++])
				add_charset = true;
		}
	}

	// RFC 9755 §3: After ENABLE UTF8=ACCEPT, MUST NOT send CHARSET in SEARCH.
	// RFC 9051 §6.4.4: In IMAP4rev2, UTF-8 is the default — omit CHARSET.
	// SORT/THREAD grammar requires charset token — force UTF-8 when appropriate.
	if (force_charset)
	{
		INETSendString(cSpace);
		if (mUTF8Accepted || mVersion >= eIMAP4rev2)
			INETSendString(i18n::CCharsetManager::sCharsetManager.GetNameFromCode(i18n::eUTF8));
		else
			INETSendString(i18n::CCharsetManager::sCharsetManager.GetNameFromCode(add_charset ? i18n::eUTF8 : i18n::eUSASCII));
	}
	else if (add_charset && mVersion < eIMAP4rev2 && !mUTF8Accepted)
	{
		INETSendString(cSpace);
		INETSendString(cSEARCH_CHARSET);
		INETSendString(cSpace);
		INETSendString(i18n::CCharsetManager::sCharsetManager.GetNameFromCode(i18n::eUTF8));
	}

	if (!spec)
	{
		INETSendString(cSpace);
		INETSendString(cSEARCH_ALL);
	}
	else
	{
		bool no_space = false;
		for(cdstrboolvect::iterator iter = items.begin(); iter != items.end(); iter++)
		{
			// (*iter).first - the string to add to search spec
			// (*iter).second - indicates whether ATOM or string processing required on the text
			
			// Don't add a space before ")"
			if (!(*iter).second && ((*iter).first == ")"))
				no_space = true;

			if (!no_space)
				INETSendString(cSpace);
			INETSendString((*iter).first, (*iter).second ? eQueueProcess : eQueueNoFlags);

			// No space following a "("
			if (!(*iter).second && ((*iter).first == "("))
				no_space = true;
			else
				no_space = false;
		}
	}
}

#pragma mark ____________________________Messages

// Do fetch envelopes
void CIMAPClient::_FetchItems(const ulvector& nums, bool uids, CMboxProtocol::EFetchItems items, bool use_saved)
{
	//StProfileSection profile("\pMulberry Profile", 200, 20);

	// Fetch info for new messages in cache
	CSequence sequence;
	const char* msgnum_txt;
	if (use_saved && mSearchSaved && MatchesSavedSearch(nums, uids))
		msgnum_txt = "$";
	else
	{
		sequence = CSequence(nums);
		msgnum_txt = sequence.GetSequenceText();
	}

	// Reset item counter for feedback
	InitItemCtr(nums.size());

	// Depends on server version
	INETStartSend("Status::IMAP::Fetching", "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect", GetCurrentMbox()->GetName());
	INETSendString(uids ? cUIDFETCH : cFETCH);
	INETSendString(cSpace);
	INETSendString(msgnum_txt);
	INETSendString(cSpace);
	if (items & CMboxProtocol::eSummary)
	{
		switch(mVersion)
		{
		case eIMAP2bis:
		default:
			INETSendString(cSUMMARY);
			break;

		case eIMAP4:
		case eIMAP4rev2:
		case eIMAP4rev1:
			if (!mHasCondstore && !mHasObjectId)
				INETSendString(cSUMMARY4);
			else
			{
				cdstring summary = "(FLAGS RFC822.SIZE UID INTERNALDATE ENVELOPE BODYSTRUCTURE";
				if (mHasCondstore)
					summary += " MODSEQ";
				if (mHasObjectId)
					summary += " EMAILID THREADID";
				summary += ")";
				INETSendString(summary);
			}
			break;
		}
	}
	else
	{
		bool spaced = false;
		INETSendString("(");
		if (items & CMboxProtocol::eEnvelope)
		{
			if (spaced) INETSendString(cSpace);
			INETSendString(cENVELOPE);
			spaced = true;
		}
		if (items & CMboxProtocol::eUID)
		{
			if (spaced) INETSendString(cSpace);
			INETSendString(cUID);
			spaced = true;
		}
		if (items & CMboxProtocol::eSize)
		{
			if (spaced) INETSendString(cSpace);
			INETSendString(cRFC822SIZE);
			spaced = true;
		}
		if (items & CMboxProtocol::eFlags)
		{
			if (spaced) INETSendString(cSpace);
			INETSendString(cFLAGS);
			if (mHasCondstore)
			{
				INETSendString(cSpace);
				INETSendString(cMODSEQ);
			}
			spaced = true;
		}
		INETSendString(")");
	}
	INETFinishSend();

} // CIMAPClient::_FetchItems

// Fetch only flags changed since a given mod-sequence (RFC 7162)
void CIMAPClient::_FetchChangedFlags(uint64_t modseq)
{
	if (!mHasCondstore || !modseq)
		return;

	INETStartSend("Status::IMAP::Fetching", "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect", GetCurrentMbox()->GetName());
	INETSendString(cUIDFETCH);
	INETSendString(" 1:* (FLAGS) (");
	INETSendString(cCHANGEDSINCE);
	INETSendString(cSpace);
	char buf[32];
	::snprintf(buf, sizeof(buf), "%llu", (unsigned long long)modseq);
	INETSendString(buf);
	INETSendString(")");
	INETFinishSend();
}

// Get header list from messages
void CIMAPClient::_ReadHeaders(const ulvector& nums, bool uids, const cdstring& hdrs)
{
	// Fetch info for new messages in cache
	CSequence sequence(nums);
	const char* msgnum_txt = sequence.GetSequenceText();

	// Reset item counter for feedback
	InitItemCtr(nums.size());

	// Issue FETCH (BODY[#]) call
	cdstring body_spec;
	if (hdrs.empty())
		body_spec = cBODYHEADER;
	else
	{
		body_spec = cBODYHEADERFIELDS;
		body_spec += cSpace;
		body_spec += "(";
		body_spec += hdrs;
		body_spec += ")";
	}
	cdstring body;
	size_t body_reserve = ::strlen(cBODYSECTIONPEEK_OUT) + body_spec.length() + 1;
	body.reserve(body_reserve);
	::snprintf(body.c_str_mod(), body_reserve, cBODYSECTIONPEEK_OUT, body_spec.c_str());

	// Issue FETCH (BODY[#]) call
	INETStartSend("Status::IMAP::Fetching", "Error::IMAP::OSErrSelect", "Error::IMAP::NoBadSelect", GetCurrentMbox()->GetName());
	INETSendString(uids ? cUIDFETCH : cFETCH);
	INETSendString(cSpace);
	INETSendString(msgnum_txt);
	INETSendString(cSpace);
	INETSendString(body);
	INETFinishSend();
}

// Get message header text from server
void CIMAPClient::_ReadHeader(CMessage* msg)
{
	// Is it a message/rfc822?
	if (msg->GetOwner())
	{
		// Try to read from server
		// Create text stream
#if __dest_os == __mac_os || __dest_os == __mac_os_x
		LHandleStream data;
#elif __dest_os == __win32_os || __dest_os == __linux_os
		LMemFileStream data;
#endif

		// Get appropriate filter
		CFilter* aFilter = new CFilterEndls;
		aFilter->SetStream(&data);

		// Get section description
		cdstring section;
		msg->GetBody()->GetPartNumber(section);

		if (msg->GetBody()->GetParts())
			// Append header spec if multiple parts
			section += ".0";
		else if (!section.empty())
			// Replace first part spec if single part
			section[section.length() - 1] = '0';

		try
		{
			// Get owning message
			CMessage* top_message = msg;
			while(top_message->GetOwner())
				top_message = top_message->GetOwner();

			// Read in from section description
			_ReadAttachment(top_message->GetMessageNumber(), section, aFilter);

#if __dest_os == __mac_os || __dest_os == __mac_os_x
			if (data.GetMarker())
#elif __dest_os == __win32_os || __dest_os == __linux_os
			if (data.GetLength())
#else
#error __dest_os
#endif
			{
#if __dest_os == __mac_os || __dest_os == __mac_os_x
				StHandleLocker lock(data.GetDataHandle());

				// Make a copy of the text
				msg->SetHeader(strndup_new(*data.GetDataHandle(), data.GetMarker()));
#elif __dest_os == __win32_os || __dest_os == __linux_os
				// Must write c-string terminator
				char end = 0;
				data.WriteBlock(&end, 1);

				// Get original data
				msg->SetHeader(data.DetachData());
#else
#error __dest_os
#endif
			}
			else
				// Give it empty string
				msg->SetHeader(NULL);

		}
		catch (...)
		{
			CLOG_LOGCATCH(...);

			// Clean up
			delete aFilter;

			CLOG_LOGRETHROW;
			throw;
		}

		// Clean up
		delete aFilter;
	}
	else
	{
		// Issue FETCH (RFC822.HEADER) call
		char msg_spec[256];
		::snprintf(msg_spec, 256, "%ld", msg->GetMessageNumber());

		// Reset item counter for feedback
		InitItemCtr(1);

		INETStartSend("Status::IMAP::FetchingOne", "Error::IMAP::OSErrReadMsg", "Error::IMAP::NoBadReadMsg", GetCurrentMbox()->GetName());
		INETSendString(cFETCH);
		INETSendString(cSpace);
		INETSendString(msg_spec);
		INETSendString(cSpace);
		INETSendString((mVersion >= eIMAP4rev1) ? cBODYPEEKHEADER_OUT : cRFC822HEADER_OUT);
		INETFinishSend();
	}

} // CIMAPClient::_ReadHeader

// Get attachment data into stream
void CIMAPClient::_ReadAttachment(unsigned long msg_num, CAttachment* attach,
									LStream* aStream, bool peek, unsigned long count, unsigned long start)
{
	// Get section description
	cdstring attach_spec;
	attach->GetPartNumber(attach_spec);

	// Servers only have to decode the standard encodings (RFC 3516 §4.3)
	if (!mHasBinary || (attach->GetContent().GetTransferEncoding() != eXtokenEncoding))
	{
		// Read in from section description
		try
		{
			StValueChanger<bool> _retry(mRetryBinary, mHasBinary);
			_ReadAttachment(msg_num, attach_spec, aStream, peek, count, start);
			return;
		}
		catch (CINETException& ex)
		{
			CLOG_LOGCATCH(CINETException&);

			// BINARY may fail with NO [PARSE] on malformed MIME parts.
			if (!mHasBinary || (ex.error() != CINETException::err_NoResponse))
			{
				CLOG_LOGRETHROW;
				throw;
			}
		}
	}

	// Read with BODY[] and decode the CTE here as the stream expects decoded data.
	std::unique_ptr<CFilter> filter(CMIMESupport::GetFilter(attach, true, false, true));
	filter->SetStream(aStream);
	filter->SetForNetwork(lendl);

	StValueChanger<bool> _binary(mHasBinary, false);
	_ReadAttachment(msg_num, attach_spec, filter.get(), peek, count, start);
}

// Get attachment data into stream
void CIMAPClient::_ReadAttachment(unsigned long msg_num, const char* attach_spec,
									LStream* aStream, bool peek, unsigned long count, unsigned long start)
{
	// Can only do [*.0] parts (message/rfc822 header) if IMAP4+
	if (mVersion == eIMAP2bis)
	{
		// Look for illegal body spec
		if ((::strcmp(attach_spec, "0") == 0) ||
			(::strcmp(attach_spec + ::strlen(attach_spec) - 2, ".0") == 0))
			return;
	}

	cdstring modified_spec = attach_spec;

	// Use IMAP4rev1 command syntax
	if (mVersion >= eIMAP4rev1)
	{
		if (::strcmp(modified_spec, "0") == 0)
			modified_spec = cBODYHEADER;
		else if ((modified_spec.length() >= 2) && ::strcmp(modified_spec.c_str() + modified_spec.length() - 2, ".0") == 0)
		{
			((char*) modified_spec.c_str())[modified_spec.length() - 1] = 0;
			modified_spec += cBODYHEADER;
		}
	}

	// BINARY can only be used with part numbers (RFC 3516 §4.2)
	bool use_binary = mHasBinary && !modified_spec.empty() && ::isdigit((unsigned char) modified_spec[modified_spec.length() - 1]);

	// Set up streams
	mRcvStream = aStream;
	mRcvOStream = NULL;

	// Reset item counter for feedback
	InitItemCtr(1);

	// Partial required?
	INETStartSend("Status::IMAP::FetchingOne", "Error::IMAP::OSErrReadMsg", "Error::IMAP::NoBadReadMsg", GetCurrentMbox()->GetName());
	if (!count)
	{
		// Issue FETCH (BODY[#]) call
		char msg[32];
		::snprintf(msg, 32, "%ld", msg_num);
		cdstring body;
		switch(mVersion)
		{
		case eIMAP2bis:
		{
			// BODY - no PEEK
			size_t body_reserve = ::strlen(cBODYSECTION_OUT) + modified_spec.length() + 1;
			body.reserve(body_reserve);
			::snprintf(body.c_str_mod(), body_reserve, cBODYSECTION_OUT, modified_spec.c_str());
			break;
		}
		default:
		{
			const char* fmt;
			if (use_binary)
				fmt = peek ? cBINARYSECTIONPEEK_OUT : cBINARYSECTION_OUT;
			else
				fmt = peek ? cBODYSECTIONPEEK_OUT : cBODYSECTION_OUT;
			size_t body_reserve = ::strlen(fmt) + modified_spec.length() + 1;
			body.reserve(body_reserve);
			::snprintf(body.c_str_mod(), body_reserve, fmt, modified_spec.c_str());
			break;
		}
		}

		INETSendString(cFETCH);
		INETSendString(cSpace);
		INETSendString(msg);
		INETSendString(cSpace);
		INETSendString(body);
	}
	else
	{
		const char* cmd = NULL;
		const char* templ = NULL;
		
		switch(mVersion)
		{
		case eIMAP2bis:
			// PARTIAL - no PEEK
			cmd = cPARTIAL;
			templ = "%d BODY[%s] %d %d";
			break;

		case eIMAP4:
		default:
			// PARTIAL - PEEK
			cmd = cPARTIAL;
			templ = peek ? "%d BODY.PEEK[%s] %d %d" : "%d BODY[%s] %d %d";
			break;

		case eIMAP4rev2:
		case eIMAP4rev1:
			// <> syntax - PEEK
			cmd = cFETCH;
			if (use_binary)
				templ = peek ? "%d BINARY.PEEK[%s]<%d.%d>" : "%d BINARY[%s]<%d.%d>";
			else
				templ = peek ? "%d BODY.PEEK[%s]<%d.%d>" : "%d BODY[%s]<%d.%d>";
			break;
		}

		// Issue (PARTIAL FETCH) BODY[#]( # #)(<#.#>) call
		cdstring msg;
		size_t msg_reserve = 64 + modified_spec.length();
		msg.reserve(msg_reserve);
		::snprintf(msg.c_str_mod(), msg_reserve, templ, msg_num, modified_spec.c_str(), start, count);

		INETSendString(cmd);
		INETSendString(cSpace);
		INETSendString(msg);
	}

	INETFinishSend();

} // CIMAPClient::_ReadAttachment

// Copy raw attachment data into stream
void CIMAPClient::_CopyAttachment(unsigned long msg_num, CAttachment* attach,
									costream* aStream, bool peek, unsigned long count, unsigned long start)
{
	// Get fetch specifier
	std::ostrstream out;
	if (attach)
	{
		// Get section description
		cdstring attach_spec;
		attach->GetPartNumber(attach_spec);

		// Use IMAP4rev1 command syntax
		if ((mVersion >= eIMAP4rev1) && (attach_spec.length() >= 2) &&
			(::strcmp(attach_spec.c_str() + attach_spec.length() - 2, ".0") == 0))
		{
			((char*) attach_spec.c_str())[attach_spec.length() - 1] = 0;
			attach_spec += cBODYHEADER;
		}

		// Do BODY[%s]
		switch(mVersion)
		{
		case eIMAP2bis:
			// BODY - no PEEK
			out << cBODYSECTION_IN << attach_spec << "]";
			break;
		default:
			// BODY - PEEK
			out << (peek ? cBODYSECTIONPEEK_IN : cBODYSECTION_IN) << attach_spec << "]";
			break;
		}
	}
	else
	{
		// No attachment => entire message body
		switch(mVersion)
		{
		case eIMAP2bis:
			out << cRFC822TEXT;
			break;

		case eIMAP4:
		default:
			out << (peek ? cRFC822TEXTPEEK : cRFC822TEXT);
			break;

		case eIMAP4rev2:
		case eIMAP4rev1:
			out << (peek ? cBODYPEEKTEXT : cBODYTEXT);
			break;
		}
	}

	// Check for partial start/length
	if (count)
	{
		// Use PARTIAL syntax for older servers
		const char* templ = NULL;
		switch(mVersion)
		{
		case eIMAP2bis:
		case eIMAP4:
		default:
			out << " " << start << " " << count;
			break;

		case eIMAP4rev2:
		case eIMAP4rev1:
			out << "<" << start << "." << count << ">";
			break;
		}
	}
	out << std::ends;
	cdstring spec;
	spec.steal(out.str());

	// Set up streams
	mRcvOStream = aStream;
	mRcvStream = NULL;

	// Reset item counter for feedback
	InitItemCtr(1);

	// Partial required?
	INETStartSend("Status::IMAP::FetchingOne", "Error::IMAP::OSErrReadMsg", "Error::IMAP::NoBadReadMsg", GetCurrentMbox()->GetName());
	char msg[32];
	::snprintf(msg, 32, "%ld", msg_num);
	if (!count)
	{
		// Issue FETCH nn (xx) call
		INETSendString(cFETCH);
		INETSendString(cSpace);
		INETSendString(msg);
		INETSendString(cSpace);
		INETSendString(spec);
	}
	else
	{
		// Determine command based on server type
		const char* cmd = NULL;
		switch(mVersion)
		{
		case eIMAP2bis:
		case eIMAP4:
		default:
			cmd = cPARTIAL;
			break;

		case eIMAP4rev2:
		case eIMAP4rev1:
			cmd = cFETCH;
			break;
		}

		// Issue (PARTIAL FETCH) nn xx( # #)(<#.#>) call
		INETSendString(cmd);
		INETSendString(cSpace);
		INETSendString(msg);
		INETSendString(cSpace);
		INETSendString(spec);
	}
	INETFinishSend();

} // CIMAPClient::_CopyAttachment

// Set specified flag
void CIMAPClient::_SetFlag(const ulvector& nums, bool uids, NMessage::EFlags flags, bool set, bool use_saved)
{
	const char* status_strid = NULL;
	const char* oserr_strid = NULL;
	const char* nobad_strid = NULL;

	// Send xFLAGS /DELETED message to server
	CSequence sequence;
	const char* msgnum_txt;
	if (use_saved && mSearchSaved && MatchesSavedSearch(nums, uids))
		msgnum_txt = "$";
	else
	{
		sequence = CSequence(nums);
		msgnum_txt = sequence.GetSequenceText();
	}

	// Form flag string
	cdstring flag;
	if (set)
		flag += cSET_FLAG;
	else
		flag += cUNSET_FLAG;

	// Add each flag
	bool got_one = false;
	if (flags & NMessage::eAnswered)
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGANSWERED;
		got_one = true;

		status_strid = "Status::IMAP::MarkingAnswered";
		oserr_strid = "Error::IMAP::OSErrAnsweredMsg";
		nobad_strid = "Error::IMAP::NoBadAnsweredMsg";
	}
	if (flags & NMessage::eFlagged)
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGFLAGGED;
		got_one = true;

		status_strid = "Status::IMAP::MarkingFlagged";
		oserr_strid = "Error::IMAP::OSErrFlaggedMsg";
		nobad_strid = "Error::IMAP::NoBadFlaggedMsg";
	}
	if (flags & NMessage::eDeleted)
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGDELETED;
		got_one = true;

		status_strid = (set ? "Status::IMAP::Deleting" : "Status::IMAP::Undeleting");
		oserr_strid = (set ? "Error::IMAP::OSErrDeleteMsg" : "Error::IMAP::OSErrUndeleteMsg");
		nobad_strid = (set ? "Error::IMAP::NoBadDeleteMsg" : "Error::IMAP::NoBadUndeleteMsg");
	}
	if (flags & NMessage::eSeen)
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGSEEN;
		got_one = true;

		status_strid = "Status::IMAP::MarkingSeen";
		oserr_strid = "Error::IMAP::OSErrSeenMsg";
		nobad_strid = "Error::IMAP::NoBadSeenMsg";
	}
	if ((flags & NMessage::eDraft) && (mVersion != eIMAP2bis))	// Only IMAP4 and above
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGDRAFT;
		got_one = true;

		status_strid = "Status::IMAP::MarkingDraft";
		oserr_strid = "Error::IMAP::OSErrDraftMsg";
		nobad_strid = "Error::IMAP::NoBadDraftMsg";
	}
	if ((flags & NMessage::eMDNSent) && (mVersion != eIMAP2bis))	// Only IMAP4 and above
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGMDNSENT;
		got_one = true;

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	if ((flags & NMessage::eForwarded) && (mVersion != eIMAP2bis))	// Only IMAP4 and above
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGFORWARDED;
		got_one = true;

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	if ((flags & NMessage::eImportant) && (mVersion != eIMAP2bis))	// Only IMAP4 and above
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGIMPORTANT;
		got_one = true;

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	if ((flags & NMessage::eJunk) && (mVersion != eIMAP2bis))
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGJUNK;
		got_one = true;

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	if ((flags & NMessage::eNotJunk) && (mVersion != eIMAP2bis))
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGNOTJUNK;
		got_one = true;

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	if ((flags & NMessage::ePhishing) && (mVersion != eIMAP2bis))
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGPHISHING;
		got_one = true;

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	if ((flags & NMessage::eSubmitPending) && (mVersion != eIMAP2bis))
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGSUBMITPENDING;
		got_one = true;

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	if ((flags & NMessage::eSubmitted) && (mVersion != eIMAP2bis))
	{
		if (got_one)
			flag += ' ';
		flag += cFLAGSUBMITTED;
		got_one = true;

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	if ((flags & NMessage::eLabels) && (mVersion != eIMAP2bis))	// Only IMAP4 and above
	{
		// Scan over all labels and add each
		for(unsigned int i = 0; i < NMessage::eMaxLabels; i++)
		{
			if (flags & (NMessage::eLabel1 << i))
			{
				if (got_one)
					flag += ' ';
				flag += CPreferences::sPrefs->mIMAPLabels.GetValue()[i];
				got_one = true;
			}
		}

		status_strid = "Status::IMAP::MarkingLabel";
		oserr_strid = "Error::IMAP::OSErrLabelMsg";
		nobad_strid = "Error::IMAP::NoBadLabelMsg";
	}
	flag += cFLAG_END;

	INETStartSend(status_strid, oserr_strid, nobad_strid, GetCurrentMbox()->GetName());
	INETSendString(uids ? cUIDSTORE : cSTORE, eQueueNoFlags, false);
	INETSendString(cSpace, eQueueNoFlags, false);
	INETSendString(msgnum_txt, eQueueNoFlags, false);

	// Only one client may start sending a message that is waiting to be submitted (RFC 5550 §5.10)
	// It is taken away without a condition, or a change made elsewhere would leave the message waiting for ever
	// UNCHANGEDSINCE modifier goes between seqset and flags (RFC 7162 §3.1.3)
	uint64_t maxModSeq = 0;
	if (set && (flags & NMessage::eSubmitted) && mHasCondstore && uids && GetCurrentMbox() && GetCurrentMbox()->IsFullOpen())
	{
		for(ulvector::const_iterator iter = nums.begin(); iter != nums.end(); iter++)
		{
			CMessage* msg = NULL;
			try { msg = GetCurrentMbox()->GetMessageUID(*iter); }
			catch (...) { CLOG_LOGCATCH(...); }

			if (msg && msg->GetModSeq() > 0)
			{
				if (msg->GetModSeq() > maxModSeq)
					maxModSeq = msg->GetModSeq();
			}
			else
			{
				maxModSeq = 0;
				break;
			}
		}
		if (maxModSeq > 0)
		{
			char buf[64];
			::snprintf(buf, sizeof(buf), " (UNCHANGEDSINCE %llu)",
				(unsigned long long)maxModSeq);
			INETSendString(buf, eQueueNoFlags, false);
		}
	}

	INETSendString(cSpace, eQueueNoFlags, false);
	INETSendString(flag, eQueueNoFlags, false);
	INETFinishSend();

	// Changed elsewhere meanwhile, so get the new state and try again unless another client is sending it
	if (maxModSeq && mLastResponse.FindTagged(cMODIFIED))
	{
		_FetchItems(nums, true, CMboxProtocol::eFlags, false);

		ulvector again;
		for(ulvector::const_iterator iter = nums.begin(); iter != nums.end(); iter++)
		{
			CMessage* msg = GetCurrentMbox()->GetMessageUID(*iter);
			if (msg && !msg->IsSubmitted() && (msg->GetModSeq() > maxModSeq))
				again.push_back(*iter);
		}
		if (again.size())
			_SetFlag(again, true, flags, true, false);
	}

} // CIMAPClient::_SetFlag

// Create mailbox with given name on server
void CIMAPClient::SendCreate(const cdstring& name, bool directory, char dir_delim)
{
	// Get full name
	cdstring wd_name = name;

	// Check for directory and append dri delim
	if (directory)
		wd_name += dir_delim;

	EncodeMailboxName(wd_name);

	// Send CREATE message to server
	INETStartSend("Status::IMAP::Creating", "Error::IMAP::OSErrCreate", "Error::IMAP::NoBadCreate", name);
	INETSendString(cCREATE);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETFinishSend();
}

// Mailbox does not exist: ask user whether to create it
// returns bool: true if it was created and the command can be sent again
bool CIMAPClient::HandleTryCreate(CMbox* mbox, const char* rsrcid)
{
	// Do not ask if the user did not start this
	if (GetMboxOwner()->GetNoErrorAlert())
		return false;

	// Mailbox object may be deleted while the question is on screen
	cdstring name = mbox->GetName();
	bool directory = mbox->IsDirectory();
	char dir_delim = mbox->GetDirDelim();

	// Ask user using sync task as this may be the mail check thread
	CErrorDialogTask* task = new CErrorDialogTask(CErrorDialog::eErrDialog_Caution,
													"ErrorDialog::Btn::Yes",
													"ErrorDialog::Btn::No",
													NULL,
													NULL,
													rsrcid,
													2,
													name);
	if (task->Go() != CErrorDialog::eBtn1)
		return false;

	SendCreate(name, directory, dir_delim);
	return true;
}

// Destination of copy or append does not exist
bool CIMAPClient::HandleCopyCreate(CMbox* mbox_to)
{
	return mLastResponse.FindTagged(cTRYCREATE) &&
			HandleTryCreate(mbox_to, "Error::IMAP::TryCreateCopy");
}

// Send the data as well if server would not use the parts it has
bool CIMAPClient::HandleCatenateRefused()
{
	if (!mCatenateParts || mLastResponse.FindTagged(cTRYCREATE))
		return false;

	mCatenateParts = NULL;
	return true;
}

// Mailbox to open does not exist, e.g. because another client deleted it
// NB Not all servers say so with a code, but any other code gives another reason
bool CIMAPClient::HandleSelectCreate(CMbox* mbox)
{
	return (mLastResponse.code == cTagNO) &&
			((::strchr(mLastResponse.GetTagged(), '[') == NULL) ||
				mLastResponse.FindTagged(cTRYCREATE) || mLastResponse.FindTagged(cNONEXISTENT)) &&
			HandleTryCreate(mbox, "Error::IMAP::TryCreateOpen");
}

// Suppress error display for TRYCREATE — the caller retries after prompting
void CIMAPClient::INETHandleError(std::exception& ex, const char* err_id, const char* nobad_id)
{
	bool is_inet = dynamic_cast<CINETException*>(&ex) != NULL;
	bool has_trycreate = mLastResponse.FindTagged(cTRYCREATE);
	if (is_inet && (has_trycreate || mCatenateParts))
		return;

	CINETClient::INETHandleError(ex, err_id, nobad_id);
}

// Copy specified message to specified mailbox
void CIMAPClient::_CopyMessage(const ulvector& nums, bool uids, CMbox* mbox_to, ulmap& copy_uids, bool use_saved)
{
	for (int attempt = 0; attempt < 2; attempt++)
	{
		try
		{
			// Get full name
			cdstring wd_name = mbox_to->GetName();
			EncodeMailboxName(wd_name);

			// Send COPY message to server
			CSequence sequence;
			const char* msgnum_txt;
			if (use_saved && mSearchSaved && MatchesSavedSearch(nums, uids))
				msgnum_txt = "$";
			else
			{
				sequence = CSequence(nums);
				msgnum_txt = sequence.GetSequenceText();
			}

			INETStartSend("Status::IMAP::Copying", "Error::IMAP::OSErrCopyMsg", "Error::IMAP::NoBadCopyMsg", GetCurrentMbox()->GetName());
			INETSendString(uids ? cUIDCOPY : cCOPY, eQueueNoFlags);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(msgnum_txt, eQueueNoFlags);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(wd_name, eQueueProcess);
			INETFinishSend();

			// Check COPYUID status from OK response text
			if (mLastResponse.FindTagged(cCOPYUID))
			{
				const cdstring& temp = mLastResponse.GetTagged();
				const char* p = ::strstrnocase(temp, cCOPYUID);
				if (p)
				{
					p += ::strlen(cCOPYUID);

					::strtoul(p, const_cast<char**>(&p), 10);
					CSequence source;
					CSequence destination;
					source.ParseSequence(&p, nums.size());
					destination.ParseSequence(&p, nums.size());

					// Add to map
					CSequence::const_iterator iter1 = source.begin();
					CSequence::const_iterator iter2 = destination.begin();
					while((iter1 != source.end()) && (iter2 != destination.end()))
					{
						copy_uids.insert(ulmap::value_type(*iter1, *iter2));
						iter1++;
						iter2++;
					}
				}
			}
			break;
		}
		catch (CINETException& ex)
		{
			CLOG_LOGCATCH(CINETException&);
			if (attempt == 0 && HandleCopyCreate(mbox_to))
			{
				copy_uids.clear();
				continue;
			}
			CLOG_LOGRETHROW;
			throw;
		}
	}
} // CIMAPClient::_CopyMessage

// Do move message to mailbox (RFC 6851)
void CIMAPClient::_MoveMessage(const ulvector& nums, bool uids, CMbox* mbox_to, bool use_saved)
{
	if (!mHasMove)
		return;

	for (int attempt = 0; attempt < 2; attempt++)
	{
		try
		{
			// Get full name
			cdstring wd_name = mbox_to->GetName();
			EncodeMailboxName(wd_name);

			// Send MOVE message to server
			CSequence sequence;
			const char* msgnum_txt;
			if (use_saved && mSearchSaved && MatchesSavedSearch(nums, uids))
				msgnum_txt = "$";
			else
			{
				sequence = CSequence(nums);
				msgnum_txt = sequence.GetSequenceText();
			}

			INETStartSend("Status::IMAP::Moving", "Error::IMAP::OSErrMoveMsg", "Error::IMAP::NoBadMoveMsg", GetCurrentMbox()->GetName());
			INETSendString(uids ? cUIDMOVE : cMOVE, eQueueNoFlags);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(msgnum_txt, eQueueNoFlags);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(wd_name, eQueueProcess);
			INETFinishSend();

			// Servers with UIDPLUS SHOULD send COPYUID in OK response (RFC 6851 §4.3)
			if (mLastResponse.FindTagged(cCOPYUID))
			{
				const cdstring& temp = mLastResponse.GetTagged();
				const char* p = ::strstrnocase(temp, cCOPYUID);
				if (p)
				{
					p += ::strlen(cCOPYUID);

					::strtoul(p, const_cast<char**>(&p), 10);
					CSequence source;
					CSequence destination;
					source.ParseSequence(&p, nums.size());
					destination.ParseSequence(&p, nums.size());
				}
			}
			break;
		}
		catch (CINETException& ex)
		{
			CLOG_LOGCATCH(CINETException&);
			if (attempt == 0 && HandleCopyCreate(mbox_to))
				continue;
			CLOG_LOGRETHROW;
			throw;
		}
	}
} // CIMAPClient::_MoveMessage

// Do copy message to stream
void CIMAPClient::_CopyMessage(unsigned long msg_num, bool uids, costream* aStream, unsigned long count, unsigned long start)
{
	// Set up streams
	mRcvOStream = aStream;
	mRcvStream = NULL;

	// Reset item counter for feedback
	InitItemCtr(1);

	// Partial required?
	INETStartSend("Status::IMAP::FetchingOne", "Error::IMAP::OSErrReadMsg", "Error::IMAP::NoBadReadMsg", GetCurrentMbox()->GetName());
	if (!count)
	{
		// Issue FETCH (RFC822) call
		char msg[32];
		::snprintf(msg, 32, "%ld", msg_num);

		INETSendString(uids ? cUIDFETCH : cFETCH);
		INETSendString(cSpace);
		INETSendString(msg);
		INETSendString(cSpace);
		switch(mVersion)
		{
		case eIMAP2bis:
		default:
			INETSendString(cdstring(cRFC822_OUT));
			break;

		case eIMAP4:
			INETSendString(cdstring(cRFC822PEEK_OUT));
			break;

		case eIMAP4rev2:
		case eIMAP4rev1:
			INETSendString(cdstring(cBODYALL_OUT));
			break;
		}
	}
	else
	{
		// Issue PARTIAL RFC822 # # call
		const char* cmd = NULL;
		const char* templ = NULL;
		switch(mVersion)
		{
		case eIMAP2bis:
		default:
			cmd = cPARTIAL;
			templ = "%d RFC822 %d %d";
			break;

		case eIMAP4:
			cmd = cPARTIAL;
			templ = "%d RFC822.PEEK %d %d";
			break;

		case eIMAP4rev2:
		case eIMAP4rev1:
			cmd = cFETCH;
			templ = "%d BODY[]<%d.%d>";
			break;
		}
		char msg[256];
		::snprintf(msg, 256, templ, msg_num, start, count);

		INETSendString(cmd);
		INETSendString(cSpace);
		INETSendString(msg);
	}
	INETFinishSend();
}

// Expunge messages
void CIMAPClient::_ExpungeMessage(const ulvector& nums, bool uids, bool use_saved)
{
	ulvector actual_uids;
	if (uids)
		actual_uids = nums;
	else
		GetCurrentMbox()->MapUIDs(nums, actual_uids);

	CSequence sequence;
	const char* msgnum_txt;
	if (use_saved && mSearchSaved && MatchesSavedSearch(nums, uids))
		msgnum_txt = "$";
	else
	{
		sequence = CSequence(actual_uids);
		msgnum_txt = sequence.GetSequenceText();
	}

	INETStartSend("Status::IMAP::Expunging", "Error::IMAP::OSErrExpunge", "Error::IMAP::NoBadExpunge", GetCurrentMbox()->GetName());
	INETSendString(cUIDEXPUNGE);
	INETSendString(cSpace);
	INETSendString(msgnum_txt);
	INETFinishSend();
}

#pragma mark ____________________________Sort/Thread

// Does server-side sorting
bool CIMAPClient::_DoesSort(ESortMessageBy sortby) const
{
	if (mHasSort)
	{
		switch(sortby)
		{
		case cSortMessageTo:
		case cSortMessageFrom:
		case cSortMessageSmart:
		case cSortMessageCc:
		case cSortMessageSubject:
		case cSortMessageDateSent:
		case cSortMessageDateReceived:
		case cSortMessageSize:
			return true;
		case cSortMessageDisplayFrom:
		case cSortMessageDisplayTo:
			return mHasSortDisplay;
		default:
			return false;
		}
	}
	else
		return false;
}

// Do server-side sort
void CIMAPClient::_Sort(ESortMessageBy sortby, EShowMessageBy show_by, const CSearchItem* search, ulvector* results, bool uids)
{
	// Replace what the server cannot do
	std::unique_ptr<CSearchItem> resolved;
	bool numbers = false;
	search = ResolveSearchItem(search, resolved, numbers);

	StValueChanger<ulvector*> change(mCurrentResults, results);
	
	INETStartSend("Status::IMAP::Sort", "Error::IMAP::OSErrSort", "Error::IMAP::NoBadSort", GetCurrentMbox()->GetName());
	INETSendString(uids ? cUIDSORT : cSORT);
	// ESORT RETURN option goes before sort criteria (RFC 5267 §3)
	if (mHasESort)
		INETSendString(cRETURN_ALL);
	INETSendString(cSpace);
	cdstring temp = "(";
	switch(show_by)
	{
	case cShowMessageAscending:
	default:
		break;
	case cShowMessageDescending:
		temp += cSORT_REVERSE;
		temp += cSpace;
		break;
	}

	switch(sortby)
	{
	case cSortMessageTo:
		temp += mHasSortDisplay ? cSORT_DISPLAYTO : cSORT_TO;
		break;
	case cSortMessageFrom:
		temp += mHasSortDisplay ? cSORT_DISPLAYFROM : cSORT_FROM;
		break;
	case cSortMessageSmart:
	{
		bool sent = GetCurrentMbox() &&
			(GetCurrentMbox()->IsSpecialUse(CMbox::eSpecialSent) ||
			 GetCurrentMbox()->IsCopyTo());
		if (sent)
			temp += mHasSortDisplay ? cSORT_DISPLAYTO : cSORT_TO;
		else
			temp += mHasSortDisplay ? cSORT_DISPLAYFROM : cSORT_FROM;
		break;
	}
	case cSortMessageCc:
		temp += cSORT_CC;
		break;
	case cSortMessageSubject:
		temp += cSORT_SUBJECT;
		break;
	case cSortMessageDateSent:
	default:
		temp += cSORT_DATE;
		break;
	case cSortMessageDateReceived:
		temp += cSORT_ARRIVAL;
		break;
	case cSortMessageSize:
		temp += cSORT_SIZE;
		break;
	case cSortMessageDisplayFrom:
		temp += cSORT_DISPLAYFROM;
		break;
	case cSortMessageDisplayTo:
		temp += cSORT_DISPLAYTO;
		break;
	}
	temp += ")";
	INETSendString(temp);
	// Parse out search hierarchy with charset
	AddSearchItem(search, true);
	INETFinishSend();
}
	
// Does server-side threading
bool CIMAPClient::_DoesThreading(EThreadMessageBy threadby) const
{
	switch(threadby)
	{
	case cThreadMessageAny:
		return mHasThreadSubject || mHasThreadReferences;
	case cThreadMessageSubject:
		return mHasThreadSubject;
	case cThreadMessageReferences:
		return mHasThreadReferences;
	default:
		return false;
	}
}

// Do server-side thread
void CIMAPClient::_Thread(EThreadMessageBy threadby, const CSearchItem* search, threadvector* results, bool uids)
{
	// Replace what the server cannot do
	std::unique_ptr<CSearchItem> resolved;
	bool numbers = false;
	search = ResolveSearchItem(search, resolved, numbers);

	StValueChanger<threadvector*> change(mThreadResults, results);
	
	INETStartSend("Status::IMAP::Thread", "Error::IMAP::OSErrThread", "Error::IMAP::NoBadThread", GetCurrentMbox()->GetName());
	INETSendString(uids ? cUIDTHREAD : cTHREAD);
	INETSendString(cSpace);
	switch(threadby)
	{
	case cThreadMessageSubject:
	default:
		INETSendString(cTHREAD_SUBJECT);
		break;
	case cThreadMessageReferences:
		INETSendString(cTHREAD_REFERENCES);
		break;
	}
	// Parse out search hierarchy with charset
	AddSearchItem(search, true);
	INETFinishSend();
}

#pragma mark ____________________________ACLs

// Set acl on server
void CIMAPClient::_SetACL(CMbox* mbox, CACL* acl)
{
	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);
	cdstring acl_txt = acl->GetFullTextRights();

	// Send SETACL message to server
	INETStartSend("Status::IMAP::SetACL", "Error::IMAP::OSErrSetACL", "Error::IMAP::NoBadSetACL", mbox->GetName());
	INETSendString(cSETACL);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETSendString(cSpace);
	INETSendString(acl_txt);
	INETFinishSend();
}

// Delete acl on server
void CIMAPClient::_DeleteACL(CMbox* mbox, CACL* acl)
{
	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);

	// Send DELETEACL message to server
	INETStartSend("Status::IMAP::DeleteACL", "Error::IMAP::OSErrDeleteACL", "Error::IMAP::NoBadDeleteACL", mbox->GetName());
	INETSendString(cDELETEACL);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETSendString(cSpace);
	INETSendString(acl->GetUID());
	INETFinishSend();

}

// Get all acls for mailbox from server
void CIMAPClient::_GetACL(CMbox* mbox)
{
	// Cache actionable mailbox
	StValueChanger<CMbox*> _change(mTargetMbox, mbox);

	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);

	// Send GETACL message to server
	INETStartSend("Status::IMAP::GetACL", "Error::IMAP::OSErrGetACL", "Error::IMAP::NoBadGetACL", mbox->GetName());
	INETSendString(cGETACL);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETFinishSend();
}

// Get allowed rights for user
void CIMAPClient::_ListRights(CMbox* mbox, CACL* acl)
{
	// Cache actionable mailbox & ACL
	StValueChanger<CMbox*> _change1(mTargetMbox, mbox);
	StValueChanger<CACL*> _change2(mACL, acl);

	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);

	// Send LISTRIGHTS message to server
	INETStartSend("Status::IMAP::ListRights", "Error::IMAP::OSErrListRights", "Error::IMAP::NoBadListRights", mbox->GetName());
	INETSendString(cLISTRIGHTS);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETSendString(cSpace);
	INETSendString(acl->GetUID());
	INETFinishSend();
}

// Get current user's rights to mailbox
void CIMAPClient::_MyRights(CMbox* mbox)
{
	// Cache actionable mailbox & ACL
	StValueChanger<CMbox*> _change(mTargetMbox, mbox);

	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);

	// Send MYRIGHTS message to server
	INETStartSend("Status::IMAP::MyRights", "Error::IMAP::OSErrMyRights", "Error::IMAP::NoBadMyRights", mbox->GetName());
	INETSendString(cMYRIGHTS);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETFinishSend();
}

#pragma mark ____________________________Quotas

// Set quota root values on server
void CIMAPClient::_SetQuota(CQuotaRoot* root)
{
	// Create list of items
	cdstring list = '(';
	bool first = true;
	const CQuotaItemList& items = root->GetItems();
	for(CQuotaItemList::const_iterator iter = items.begin(); iter != items.end(); iter++)
	{
		// Prepend space if required
		if (!first)
			list += ' ';
		else
			first = false;

		// Add item name
		list += (*iter).GetItem();
		list += ' ';
		list += cdstring((*iter).GetMax());
	}
	list += ')';

	cdstring wd_name = root->GetName();
	EncodeMailboxName(wd_name);

	// Send SETQUOTA message to server
	INETStartSend("Status::IMAP::SetQuota", "Error::IMAP::OSErrSetQuota", "Error::IMAP::NoBadSetQuota", GetCurrentMbox()->GetName());
	INETSendString(cSETQUOTA);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETSendString(cSpace);
	INETSendString(list);
	INETFinishSend();
}

// Get quota root values from server
void CIMAPClient::_GetQuota(CQuotaRoot* root)
{
	cdstring wd_name = root->GetName();
	EncodeMailboxName(wd_name);

	// Send GETQUOTA message to server
	INETStartSend("Status::IMAP::GetQuota", "Error::IMAP::OSErrGetQuota", "Error::IMAP::NoBadGetQuota", GetCurrentMbox()->GetName());
	INETSendString(cGETQUOTA);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETFinishSend();
}

// Get quota roots for a mailbox
void CIMAPClient::_GetQuotaRoot(CMbox* mbox)
{
	// Cache actionable mailbox
	StValueChanger<CMbox*> _change(mTargetMbox, mbox);

	// Get full name
	cdstring wd_name = mbox->GetName();
	EncodeMailboxName(wd_name);

	// Send GETQUOTAROOT message to server
	INETStartSend("Status::IMAP::GetQuotaRoot", "Error::IMAP::OSErrGetQuotaRoot", "Error::IMAP::NoBadGetQuotaRoot", mbox->GetName());
	INETSendString(cGETQUOTAROOT);
	INETSendString(cSpace);
	INETSendString(wd_name, eQueueProcess);
	INETFinishSend();
}

#pragma mark ____________________________Others

// Get length of manually processed literal
int CIMAPClient::GetManualLiteralLength()
{
	// Check for piece of a message
	if (mProcessText)
		return mProcessText->length();

	// Check for cached mbox message and one that is not local
	if (mProcessMessage->GetMbox() &&
		!mProcessMessage->IsSubMessage() &&
		!dynamic_cast<CLocalMessage*>(mProcessMessage))
		return mProcessMessage->GetSize();
	else
	{
		// Create counting stream
		ctrbuf ctr;
		std::ostream octr(&ctr);

		// Make sure right line endings are used
		costream stream_out(&octr, eEndl_CRLF);

		// Write message to stream (indicate we want a copy of the original message)
		mProcessMessage->WriteToStream(stream_out, mDummyFiles, NULL, true);

		// Return byte count
		return ctr.get_size();
	}
}

// Send manual literal
void CIMAPClient::SendManualLiteral()
{
	// Check for piece of a message
	if (mProcessText)
	{
		mStream->write(mProcessText->c_str(), mProcessText->length());
		return;
	}

	// Write message to network stream
	CNetworkAttachProgress progress;

	// Message may not have body if only temporary
	if (mProcessMessage->GetBody())
		progress.SetTotal(mProcessMessage->GetBody()->CountParts());
	else
		progress.SetTotal(1);

	// Make sure right line endings are used
	costream stream_out(mStream, eEndl_CRLF);

	try
	{
		// Write message to stream (indicate we want a copy of the original message)
		mProcessMessage->WriteToStream(stream_out, mDummyFiles, &progress, true);
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		// Literal only partly sent so connection is out of step with the server - force it closed
		if (mStream)
			mStream->TCPAbort();

		CLOG_LOGRETHROW;
		throw;
	}
}

#pragma mark ____________________________Handle Errors

// Force reconnect
void CIMAPClient::INETRecoverReconnect()
{
	CMailControl::MboxServerReconnect(GetMboxOwner());
}

// Force disconnect
void CIMAPClient::INETRecoverDisconnect()
{
	CMailControl::MboxServerDisconnect(GetMboxOwner());
}

// Wait to reconnect
bool CIMAPClient::INETRecoverWait()
{
	return CMailControl::MboxServerWait(GetMboxOwner());
}

// Handle an error condition
void CIMAPClient::INETDisplayError(std::exception& ex, const char* err_id, const char* nobad_id)
{
	// A connection waiting to reconnect expects network failures - only report refusals
	if (GetMboxOwner() && GetMboxOwner()->NeedsReconnect() && !INETIsRefused(ex))
		return;

	// Nothing to report yet if there is another way to read it
	CINETException* iex = dynamic_cast<CINETException*>(&ex);
	if (mRetryBinary && iex && (iex->error() == CINETException::err_NoResponse))
		return;

	CINETClient::INETDisplayError(ex, err_id, nobad_id);
}

// Descriptor for object error context
const char*	CIMAPClient::INETGetErrorDescriptor() const
{
	return "Mailbox: ";
}

bool CIMAPClient::MatchesSavedSearch(const ulvector& nums, bool uids) const
{
	// Saved results are message numbers
	if (uids || mSavedSearchResults.empty())
		return false;
	if (nums.size() != mSavedSearchResults.size())
		return false;
	ulvector sorted_nums(nums);
	std::sort(sorted_nums.begin(), sorted_nums.end());
	return sorted_nums == mSavedSearchResults;
}

#pragma mark ____________________________IDLE

void CIMAPClient::_Tickle(bool force_tickle)
{
	// Only if we have a stream
	if (!mStream)
		return;

	// Dead connection, or idle for longer than any tickle allows (e.g. after sleep)
	if ((mStream->TCPGetState() < CTCPSocket::TCPConnected) || _TickleExpired())
	{
		// Write to log file
		mLog.LogEntry("Tickle Abort due to dead connection or excess idle time");

		// IDLE is over with the connection
		mIdleState = eIdleOff;

		// Force abort and reconnect
		_TickleAbort();
		return;
	}

	if (mIdleState == eIdleActive)
	{
		// Server has something to report or has not been spoken to for a long time
		if (mStream->HasPendingData() || ShouldReIdle())
		{
			_EndIdle();
			_StartIdle();
		}
	}
	else if (ShouldStartIdle())
	{
		// Other commands are often followed by more
		unsigned long idleStartDelay = CPreferences::sPrefs ? CPreferences::sPrefs->mIdleStartDelay.GetValue() : 1;
		if (::difftime(::time(NULL), mStream->GetTimer()) >= idleStartDelay)
			_StartIdle();
	}
	else
	{
		CINETClient::_Tickle(force_tickle);
	}
}

bool CIMAPClient::ShouldStartIdle()
{
	// Delay before retrying IDLE after a failure
	unsigned long idleRetryDelay = CPreferences::sPrefs ? CPreferences::sPrefs->mIdleRetryDelay.GetValue() : 30;

	return mHasIdle &&
		mIdleState == eIdleOff &&
		mStream != NULL &&
		(GetCurrentMbox() != NULL || mNotifyActive) &&
		mVersion >= eIMAP4rev1 &&
		(mIdleStartTime == 0 || ::difftime(::time(NULL), mIdleStartTime) >= idleRetryDelay);
}

bool CIMAPClient::ShouldReIdle() const
{
	unsigned long tickleInterval = CPreferences::sPrefs ? CPreferences::sPrefs->mTickleInterval.GetValue() : 25 * 60;
	return mIdleState == eIdleActive &&
		::difftime(::time(NULL), mIdleStartTime) >= tickleInterval;
}

void CIMAPClient::_StartIdle()
{
	if (!ShouldStartIdle())
		return;

	try
	{
		mIdleState = eIdleRequested;

		// Prevent changing status which is already set
		StINETClientSilent silent(this);

		INETStartSend("Status::IMAP::Checking", "Error::IMAP::OSErrCheck", "Error::IMAP::NoBadCheck", GetCurrentMbox() ? GetCurrentMbox()->GetName() : cdstring::null_str, false);
		::strcpy(mIdleTag, mTag);
		INETSendString(cIDLE, eQueueNoFlags, false);
		INETFinishSend(false);

		mIdleState = eIdleActive;
		mIdleStartTime = ::time(NULL);
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);
		mIdleState = eIdleOff;
		mIdleStartTime = ::time(NULL);
	}
}

void CIMAPClient::_EndIdle()
{
	if (mIdleState != eIdleActive)
		return;

	try
	{
		mIdleState = eIdleEnding;

		cdstring done_line = cDONE;
		done_line += net_endl;
		*mStream << done_line.c_str() << std::flush;
		mStream->TimerReset();

		if (mAllowLog && mLog.DoLog())
			*mLog.GetLog() << done_line << std::flush;

		// Restore the IDLE tag so INETProcess matches it
		char saved_tag[16];
		::strcpy(saved_tag, mTag);
		::strcpy(mTag, mIdleTag);
		INETProcess();
		::strcpy(mTag, saved_tag);

		mIdleState = eIdleOff;

		// Only wait before the next one after a failure
		mIdleStartTime = 0;
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);
		mIdleState = eIdleOff;
	}
}

void CIMAPClient::ExitIdleIfActive()
{
	if (mIdleState == eIdleActive)
		_EndIdle();
}

#pragma mark ____________________________Parsing

// Parse text sent by server (advance pointer to next bit to be parsed)
void CIMAPClient::IMAPParseResponse(char** txt, CINETClientResponse* response)
{
	// RFC 9051 §11.3: before authentication, only CAPABILITY and status
	// responses are meaningful — those are handled by the base class
	if (!mAuthenticated)
		return;

	// Found a mailbox - do this here to improve performance
	if (::stradvtokcmp(txt,cLIST)==0)
	{
		response->code = cStarLIST;
		IMAPParseListLsub(txt, false);
	}

	// Found a subscribed mailbox - do this here to improve performance
	else if (::stradvtokcmp(txt,cLSUB)==0)
	{
		response->code = cStarLSUB;
		IMAPParseListLsub(txt, true);
	}

	// Found a mailbox - do this here to improve performance
	else if (::stradvtokcmp(txt,cMAILBOX)==0)
	{
		response->code = cStarMAILBOX;
		IMAPParseMailbox(txt, GetMboxOwner()->GetMailAccount()->GetDirDelim(), NMbox::eNoInferiors);
	}

	// Got search spec
	else if (::stradvtokcmp(txt,cSEARCH)==0)
	{
		response->code = cStarSEARCH;
		IMAPParseSearch(txt);
	}

	// Got ESEARCH spec (RFC 4731)
	else if (::stradvtokcmp(txt,cESEARCH)==0)
	{
		response->code = cStarSEARCH;
		IMAPParseESearch(txt);
	}

	// Got status
	else if (::stradvtokcmp(txt,cSTATUS)==0)
	{
		response->code = cStarSTATUS;
		IMAPParseStatus(txt);
	}

	// Flags so parse them
	else if (::stradvtokcmp(txt,cFLAGS)==0)
		response->code = cStarFLAGS;

	else if (::stradvtokcmp(txt,cBBOARD)==0)
		response->code = cStarBBOARD;

	// E X T E N S I O N S

	// SORT/THREAD
	else if (::stradvtokcmp(txt,cSORT)==0)
	{
		response->code = cStarSORT;
		IMAPParseSort(txt);
	}
	else if (::stradvtokcmp(txt,cTHREAD)==0)
	{
		response->code = cStarTHREAD;
		IMAPParseThread(txt);
	}

	// ACL
	else if (::stradvtokcmp(txt,cACL)==0)
	{
		response->code = cStarACL;
		IMAPParseACL(txt);
	}

	else if (::stradvtokcmp(txt,cLISTRIGHTS)==0)
	{
		response->code = cStarLISTRIGHTS;
		IMAPParseListRights(txt);
	}

	else if (::stradvtokcmp(txt,cMYRIGHTS)==0)
	{
		response->code = cStarMYRIGHTS;
		IMAPParseMyRights(txt);
	}

	// QUOTA
	else if (::stradvtokcmp(txt,cQUOTA)==0)
	{
		response->code = cStarQUOTA;
		IMAPParseQuota(txt);
	}

	else if (::stradvtokcmp(txt,cQUOTAROOT)==0)
	{
		response->code = cStarQUOTAROOT;
		IMAPParseQuotaRoot(txt);
	}

	// NAMESPACE
	else if (::stradvtokcmp(txt,cNAMESPACE)==0)
	{
		response->code = cStarNAMESPACE;
		IMAPParseNamespace(txt);
	}

	// ID (RFC 2971)
	else if (::stradvtokcmp(txt,cIMAP_ID)==0)
	{
		response->code = cStarID;
		IMAPParseID(txt);
	}

	// LANGUAGE (RFC 5255)
	else if (::stradvtokcmp(txt, cLANGUAGE) == 0)
	{
		response->code = cStarLANGUAGE;
		IMAPParseLanguage(txt);
	}

	// COMPARATOR (RFC 5255)
	else if (::stradvtokcmp(txt, cCOMPARATOR) == 0)
	{
		response->code = cStarCOMPARATOR;
		IMAPParseComparator(txt);
	}

	// ENABLED (RFC 5161 / RFC 9051)
	else if (::stradvtokcmp(txt, "ENABLED") == 0)
	{
		while (**txt == ' ') (*txt)++;

		// IMAP4rev2 enabled — upgrade negotiated version
		if (::strstrnocase(*txt, cIMAP4REV2) != NULL)
		{
			mVersion = eIMAP4rev2;
			GetMboxOwner()->SetType(cType_IMAP4rev2);
			SetRev2FoldedInCapabilities();
		}

		bool gotQResync = (::strstrnocase(*txt, cIMAP_QRESYNC) != NULL);
		bool gotCondstore = (::strstrnocase(*txt, cIMAP_CONDSTORE) != NULL);
		// ENABLE QRESYNC implicitly enables CONDSTORE
		if (!gotQResync)
			mHasQResync = false;
		if (!gotCondstore && !gotQResync)
			mHasCondstore = false;

		// RFC 9755: UTF8=ACCEPT enabled
		if (::strstrnocase(*txt, cIMAP_UTF8_ACCEPT) != NULL)
			mUTF8Accepted = true;
	}

	// VANISHED (RFC 7162 §3.2.10)
	else if (::stradvtokcmp(txt, cVANISHED) == 0)
	{
		response->code = cStarVANISHED;
		IMAPParseVanished(txt);
	}

	// GENURLAUTH (RFC 4467)
	else if (::stradvtokcmp(txt, cGENURLAUTH) == 0)
	{
		response->code = cStarGENURLAUTH;
		IMAPParseGenUrlAuth(txt);
	}

	// URLFETCH (RFC 4467, RFC 5524)
	else if (::stradvtokcmp(txt, cURLFETCH) == 0)
	{
		response->code = cStarURLFETCH;
		IMAPParseUrlFetch(txt);
	}

	else
		// Handle <n> message
		IMAPParseMessageResponse(txt,response);

} // CIMAPClient::IMAPParseResponse

// Parse <n> message text sent by server
void CIMAPClient::IMAPParseMessageResponse(char** txt, CINETClientResponse* response)
{
	// RFC 9051 §11.3: ignore message/mailbox status responses
	// when no mailbox is selected
	if (!GetCurrentMbox())
		return;

	// Get message number and ptr to message text
	char* end;
	unsigned long num = ::strtoul(*txt, &end, 10);
	*txt = end;

	// Look for message data
	if (::stradvtokcmp(txt, cMSGEXISTS)==0)
	{
		// Force update of window if change
		if (GetCurrentMbox())
		{
			unsigned long old = GetCurrentMbox()->GetNumberFound();
			if (num != old)
			{
				mMboxReload = GetCurrentMbox()->IsFullOpen();
				mMboxUpdate = true;
				mMboxNew += num - old;
			}
			GetCurrentMbox()->SetNumberFound(num);
		}

		response->code = cMsgEXISTS;
	}
	else if (::stradvtokcmp(txt, cMSGRECENT)==0)
	{
		// Force update of window if change
		if (GetCurrentMbox())
		{
			unsigned long old = GetCurrentMbox()->GetNumberRecent();
			if (num != old)
			{
				mMboxReset = GetCurrentMbox()->IsFullOpen();
				mMboxUpdate = true;
			}

			GetCurrentMbox()->SetNumberRecent(num);
		}

		response->code = cMsgRECENT;
	}
	else if (::stradvtokcmp(txt, cMSGEXPUNGE)==0)
	{
		// Always force window update
		if (GetCurrentMbox())
		{
			mMboxReset = GetCurrentMbox()->IsFullOpen();
			mMboxUpdate = true;

			if (mMboxReset)
				IMAPExpungeMessage(num);
		}
		response->code = cMsgEXPUNGE;
	}
	else if (::stradvtokcmp(txt, cMSGSTORE)==0)
	{
		response->code = cMsgSTORE;
		// Guard against EXISTS arriving after response references new messages
		if (GetCurrentMbox() && num <= GetCurrentMbox()->GetNumberFound())
			SetMessage(num);
		else
			mCurrent_msg = NULL;
		IMAPParseFetch(txt);
	}
	else if (::stradvtokcmp(txt, cMSGFETCH)==0)
	{
		response->code = cMsgFETCH;
		mFetchNum = num;
		// Guard against EXISTS arriving after response references new messages
		if (GetCurrentMbox() && num <= GetCurrentMbox()->GetNumberFound())
			SetMessage(num);
		else
			mCurrent_msg = NULL;
		IMAPParseFetch(txt);
	}
	else if (::stradvtokcmp(txt, cMSGCOPY)==0)
	{
		response->code = cMsgCOPY;
		// Guard against EXISTS arriving after response references new messages
		if (GetCurrentMbox() && num <= GetCurrentMbox()->GetNumberFound())
			SetMessage(num);
		else
			mCurrent_msg = NULL;
	}
	else
		response->code = cResponseError;

} // CIMAPClient::IMAPParseMessageResponse

// Parse list message
void CIMAPClient::IMAPParseListLsub(char** txt, bool lsub)
{
	char* p;
	NMbox::EFlags new_flags = NMbox::eNone;
	unsigned char special_use = CMbox::eSpecialNone;
	bool nonexistent = false;

	// Look for bracket
	p = ::strmatchbra(txt);
	if (!p)
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	while(p && *p)
	{

		// Look for all posibilities
		if (CheckStrAdv(&p, cMBOXFLAGMARKED))
			new_flags = (NMbox::EFlags) (new_flags | NMbox::eMarked);

		else if (CheckStrAdv(&p, cMBOXFLAGNOINFERIORS))
			new_flags = (NMbox::EFlags) (new_flags | NMbox::eNoInferiors);

		else if (CheckStrAdv(&p, cMBOXFLAGNOSELECT))
			new_flags = (NMbox::EFlags) (new_flags | NMbox::eNoSelect);

		else if (CheckStrAdv(&p,cMBOXFLAGUNMARKED))
			new_flags = (NMbox::EFlags) (new_flags | NMbox::eUnMarked);

		else if (CheckStrAdv(&p, cMBOXFLAGHASCHILDREN))
			new_flags = (NMbox::EFlags) (new_flags | NMbox::eHasExpanded | NMbox::eHasInferiors);

		else if (CheckStrAdv(&p, cMBOXFLAGHASNOCHILDREN))
			new_flags = (NMbox::EFlags) (new_flags | NMbox::eHasExpanded);

		else if (CheckStrAdv(&p, cMBOXFLAGSUBSCRIBED))
		{
			new_flags = (NMbox::EFlags) (new_flags | NMbox::eSubscribed);
			mFindingSubs = true;
		}

		else if (CheckStrAdv(&p, cMBOXFLAGNONEXISTENT))
			nonexistent = true;

		else if (CheckStrAdv(&p, cMBOXFLAGREMOTE))
			new_flags = (NMbox::EFlags) (new_flags | NMbox::eNoSelect);

		// RFC 6154 Special-Use attributes
		else if (CheckStrAdv(&p, cMBOXFLAGSPECIAL_ALL))
			special_use |= CMbox::eSpecialAll;
		else if (CheckStrAdv(&p, cMBOXFLAGSPECIAL_ARCHIVE))
			special_use |= CMbox::eSpecialArchive;
		else if (CheckStrAdv(&p, cMBOXFLAGSPECIAL_DRAFTS))
			special_use |= CMbox::eSpecialDrafts;
		else if (CheckStrAdv(&p, cMBOXFLAGSPECIAL_FLAGGED))
			special_use |= CMbox::eSpecialFlagged;
		else if (CheckStrAdv(&p, cMBOXFLAGSPECIAL_JUNK))
			special_use |= CMbox::eSpecialJunk;
		else if (CheckStrAdv(&p, cMBOXFLAGSPECIAL_SENT))
			special_use |= CMbox::eSpecialSent;
		else if (CheckStrAdv(&p, cMBOXFLAGSPECIAL_TRASH))
			special_use |= CMbox::eSpecialTrash;
		else if (CheckStrAdv(&p, cMBOXFLAGSPECIAL_IMPORTANT))
			special_use |= CMbox::eSpecialImportant;

		else
		{
			// Unknown flag - ignore
			while(*p == ' ') p++;
			p = ::strpbrk(p, SPACE);
		}
	}

	// NB One that is still subscribed must not look like a directory, as those are not added to the subscribed list
	if (nonexistent && !(new_flags & NMbox::eSubscribed))
		new_flags = (NMbox::EFlags) (new_flags | NMbox::eNoSelect);

	// Now get directory delim - remove special quote
	char* delim = ::strgetquotestr(txt);

	if (!delim || ((::strlen(delim) > 1) && (::strcmp(delim, cNIL) != 0)))
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}
	else if (::strcmp(delim, cNIL) == 0)
		*delim = 0;

	// Now get rest of name as mailbox
	cdstring new_name;
	// \Subscribed flag from LIST-EXTENDED sets mFindingSubs in flag loop;
	// only fall back to the lsub parameter if \Subscribed was not seen.
	if (!(new_flags & NMbox::eSubscribed))
		mFindingSubs = lsub;

	// RFC 5465 §5.4: \NonExistent means mailbox was deleted — remove from hierarchy
	// NB One that is still subscribed stays so that the user can unsubscribe it, and one with children stays as a directory
	// NB Children are not reported when only the IDs of some mailboxes are requested
	if (nonexistent && !mMailboxIds && !(new_flags & (NMbox::eSubscribed | NMbox::eHasInferiors)))
	{
		char* mbox_name = INETParseString(txt);
		if (mbox_name && *mbox_name)
		{
			DecodeMailboxName(mbox_name);

			// Cannot be selected any more - the flag goes again if the server creates it anew before the task runs
			CMboxList mboxlist;
			GetMboxOwner()->FindMbox(mbox_name, mboxlist);
			for(CMboxList::iterator iter = mboxlist.begin(); iter != mboxlist.end(); iter++)
			{
				if (!static_cast<CMbox*>(*iter)->IsOpenSomewhere())
					static_cast<CMbox*>(*iter)->SetFlags(NMbox::eNoSelect);
			}

			// The mailbox may be in use further up so remove it later
			CServerRemovedMailboxTask* task = new CServerRemovedMailboxTask(GetMboxOwner()->GetAccountName(), mbox_name);
			task->Go();
		}
		delete[] mbox_name;
	}
	else if (GetMboxOwner()->IsCloned())
	{
		// NB RFC 9051 has this in the reply to SELECT, but the connection of an open mailbox has no lists
		char* mbox_name = INETParseString(txt);
		if (mbox_name)
		{
			DecodeMailboxName(mbox_name);
			new_name.steal(mbox_name);
		}
	}
	else
	{
		// During NOTIFY IDLE, mCurrentWD is stale — force AddMbox
		// to use FindMatchingList for correct hierarchy placement
		StValueChanger<CMboxList*> _wd(mCurrentWD,
			(mNotifyActive && mIdleState != eIdleOff) ? (CMboxList*) NULL : mCurrentWD);
		new_name = IMAPParseMailbox(txt, *delim, new_flags, special_use);
	}

	// Parse extended data items after mailbox name (RFC 5258 / RFC 9051 §6.3.9.7)
	if (*txt)
	{
		while(**txt == ' ') (*txt)++;
		if (**txt == '(')
		{
			(*txt)++;

			while (**txt && **txt != ')')
			{
				while (**txt == ' ') (*txt)++;

				// Tag may be a quoted string
				cdstring tag;
				if (**txt != '(')
					tag.steal(INETParseListString(txt));

				// RFC 9051 §6.3.9.7: OLDNAME ("old-name")
				if (::strcmpnocase(tag, "OLDNAME") == 0)
				{
					while (**txt == ' ') (*txt)++;
					if (**txt == '(')
					{
						(*txt)++;
						while (**txt == ' ') (*txt)++;
						char* old_name = INETParseString(txt);

						// NB Cyrus IMAP goes on sending this in replies to LIST, when there may be a new mailbox with the old name
						if (old_name && *old_name && !new_name.empty() && !mCurrentWD)
						{
							// Decode modified UTF-7 if needed
							DecodeMailboxName(old_name);

							// The mailbox may be in use further up so rename it later
							CServerRenamedMailboxTask* task = new CServerRenamedMailboxTask(GetMboxOwner()->GetAccountName(), old_name, new_name);
							task->Go();

							delete[] old_name;
						}
						else
							delete[] old_name;

						while (**txt == ' ') (*txt)++;
						if (**txt == ')') (*txt)++;
					}
				}
				else
				{
					// Skip unknown extended data item (balanced parentheses)
					if (**txt == '(')
					{
						int depth = 1;
						(*txt)++;
						while (**txt && depth > 0)
						{
							if (**txt == '(') depth++;
							else if (**txt == ')') depth--;
							(*txt)++;
						}
					}
				}
			}

			if (**txt == ')') (*txt)++;
		}
	}

} // CIMAPClient::IMAPParseList

// Parse mailbox message
cdstring CIMAPClient::IMAPParseMailbox(char** txt, char delim, NMbox::EFlags mbox_flags, unsigned char special_use)
{
	CMbox* mbox = NULL;
	cdstring result;
	bool isWDMbox = false;
	bool dispose_str = false;

	// Remove leading space
	char* mbox_name = *txt;
	while(*mbox_name == ' ') mbox_name++;

	// If quoted get in normal way
	if (*mbox_name == '\"')
		mbox_name = ::strgetquotestr(txt);

	// Look for string literal
	else if (*mbox_name == '{')
	{
		mbox_name = INETParseString(txt);

		// Flag so that it will be disposed of on exit
		dispose_str = true;
	}
	else
	{
		// Look for CR or extended data and terminate
		while(**txt && (**txt != '\r') &&
				!((mVersion >= eIMAP4rev1) && (**txt == ' ') && (*(*txt + 1) == '(')))
			(*txt)++;
		if (**txt)
			*(*txt)++ = 0;
	}

	// Must have a name
	if (!mbox_name)
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	// Check for actual name and not doing delimiter descovery
	if (!mFindingHier && *mbox_name)
	{
		{
#if 0
			// Do not do '.' & '..' in unix
			// Do not do mbox that ends with hierarchy character
			short len = ::strlen(mbox_name);
			char* p = &mbox_name[len-1];
			char* q = p;
			if ((*p == GetMboxOwner()->GetMailAccount()->GetDirDelim()) ||
				((len == 1) && (mbox_name[0] == '.'))  ||
				((len == 2) && (mbox_name[0] == '.') && (mbox_name[1] == '.'))  ||
				((len > 1) && (*p-- == '.') && (*p == '/')) ||
				((len > 2) && (*q-- == '.') && (*q-- == '.') && (*q == '/')) ||
				())
			{
				if (dispose_str)
					delete[] mbox_name;
				return NULL;
			}
			else
#endif
			// Do not do 'INBOX'
			if (::strcmpnocase(mbox_name, cINBOX) == 0)
			{
				if (dispose_str)
					delete[] mbox_name;

				CMbox* inbox = GetMboxOwner()->GetINBOX();

				// Always reset dir delim and flags
				inbox->SetDirDelim(delim);
				inbox->SetListFlags(mbox_flags);
				if (special_use)
					inbox->SetSpecialUse(special_use);

				return cINBOX;
			}
		}

		// Display status and bump count
		BumpItemCtr(mFindingSubs ? "Status::IMAP::SubscribeFind" : "Status::IMAP::MailboxFind");

		// Decode modified UTF-7 (not needed when UTF-8 is active or rev2)
		if (DecodeMailboxName(mbox_name, dispose_str))
			dispose_str = true;
		result = mbox_name;

		// Always reset directory delimiter in mailbox lists
		if (mCurrentWD)
			mCurrentWD->SetDirDelim(delim);

		// Always create
		mbox = new CMbox(GetMboxOwner(), mbox_name, delim, mCurrentWD, mFindingSubs);
		mbox->SetFlags(mbox_flags);
		if (special_use)
			mbox->SetSpecialUse(special_use);

		// Add to its list - maybe deleted if duplicate
		mbox = mbox->AddMbox();
	}
	else
	{
		// No name => doing hierarchy character descovery

		// Synchronise dir delim with account
		if (GetMboxOwner()->GetMailAccount()->GetDirDelim() != delim)
		{
			GetMboxOwner()->GetMailAccount()->SetDirDelim(delim);
			CPreferences::sPrefs->mMailAccounts.SetDirty(true);
		}
	}

	if (dispose_str)
		delete[] mbox_name;

	return result;

} // CIMAPClient::IMAPParseMailbox

// Parse search message
void CIMAPClient::IMAPParseSearch(char** txt)
{
	// Add search results to mailbox
	unsigned long msg_num = ::strtoul(*txt, txt, 10);
	while(msg_num && *txt && **txt && (**txt != '\r'))	// NB msgnum == 0 => error
	{
		if (mCurrentResults)
			mCurrentResults->push_back(msg_num);
		msg_num = ::strtoul(*txt, txt, 10);
	}

	// Check for trailing number
	if (msg_num && mCurrentResults)
		mCurrentResults->push_back(msg_num);

} // CIMAPClient::IMAPParseSearch

// Parse ESEARCH response (RFC 4731, RFC 5267)
void CIMAPClient::IMAPParseESearch(char** txt)
{
	char* p = *txt;

	// Extract TAG from correlator "(TAG "value")" if present
	cdstring esearchTag;
	while(*p == ' ') p++;
	if (*p == '(')
	{
		p++;
		while(*p == ' ') p++;
		if (::strncmpnocase(p, "TAG", 3) == 0 && (p[3] == ' ' || p[3] == '"'))
		{
			p += 3;
			while(*p == ' ') p++;
			if (*p == '"')
			{
				p++;
				const char* tagStart = p;
				while(*p && *p != '"') p++;
				esearchTag.assign(tagStart, p - tagStart);
				if (*p == '"') p++;
			}
		}
		while(*p && *p != ')') p++;
		if (*p == ')') p++;
	}

	// Determine target: command response or unsolicited UPDATE context
	ulvector* results = mCurrentResults;
	bool context_update = !mContextTag.empty() && (esearchTag == mContextTag);

	if (!results && !context_update)
	{
		*txt = p;
		return;
	}

	// Skip optional UID indicator
	while(*p == ' ') p++;
	if (::strncmpnocase(p, "UID", 3) == 0 && (p[3] == ' ' || p[3] == 0))
		p += 3;

	// Parse result data items
	mSearchCount = 0;
	mSearchMin = 0;
	mSearchMax = 0;

	while(*p)
	{
		while(*p == ' ') p++;
		if (!*p)
			break;

		if (::strncmpnocase(p, "ALL", 3) == 0 && (p[3] == ' ' || p[3] == 0))
		{
			p += 3;
			while(*p == ' ') p++;
			CSequence seq;
			seq.ParseSequence(const_cast<const char**>(&p));
			if (results)
			{
				for (CSequence::const_iterator iter = seq.begin(); iter != seq.end(); iter++)
					results->push_back(*iter);
			}
		}
		else if (::strncmpnocase(p, "COUNT", 5) == 0 && (p[5] == ' ' || p[5] == 0))
		{
			p += 5;
			while(*p == ' ') p++;
			mSearchCount = ::strtoul(p, &p, 10);
		}
		else if (::strncmpnocase(p, "MIN", 3) == 0 && (p[3] == ' ' || p[3] == 0))
		{
			p += 3;
			while(*p == ' ') p++;
			mSearchMin = ::strtoul(p, &p, 10);
		}
		else if (::strncmpnocase(p, "MAX", 3) == 0 && (p[3] == ' ' || p[3] == 0))
		{
			p += 3;
			while(*p == ' ') p++;
			mSearchMax = ::strtoul(p, &p, 10);
		}
		else if (::strncmpnocase(p, "MODSEQ", 6) == 0 && (p[6] == ' ' || p[6] == 0))
		{
			p += 6;
			while(*p == ' ') p++;
			uint64_t modseq = ::strtoull(p, &p, 10);
			if (GetCurrentMbox() && modseq > GetCurrentMbox()->GetHighestModSeq())
				GetCurrentMbox()->SetHighestModSeq(modseq);
		}
		else if (::strncmpnocase(p, "ADDTO", 5) == 0 && (p[5] == ' ' || p[5] == 0))
		{
			// RFC 5267 §4.3.3: ADDTO (pos seqset [pos seqset ...])
			p += 5;
			while(*p == ' ') p++;
			if (*p == '(')
			{
				p++;
				while (*p && *p != ')')
				{
					while(*p == ' ') p++;
					if (*p == ')') break;
					char* p_orig = p;
					unsigned long position = ::strtoul(p, &p, 10);
					(void)position;
					while(*p == ' ') p++;
					CSequence seq;
					seq.ParseSequence(const_cast<const char**>(&p));

					// If p has not moved we are in trouble and must break out of the loop with an exception
					if (p == p_orig)
					{
						CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
						throw CINETException(CINETException::err_BadParse);
					}
					// Bring the view up to date once all of the response is known
					if (context_update && GetCurrentMbox() && GetCurrentMbox()->AddViewMatches(seq))
					{
						mMboxReload = GetCurrentMbox()->IsFullOpen();
						mMboxUpdate = true;
					}
				}
				if (*p == ')') p++;
			}
		}
		else if (::strncmpnocase(p, "REMOVEFROM", 10) == 0 && (p[10] == ' ' || p[10] == 0))
		{
			// RFC 5267 §4.3.4: REMOVEFROM (pos seqset [pos seqset ...])
			p += 10;
			while(*p == ' ') p++;
			if (*p == '(')
			{
				p++;
				while (*p && *p != ')')
				{
					while(*p == ' ') p++;
					if (*p == ')') break;
					char* p_orig = p;
					unsigned long position = ::strtoul(p, &p, 10);
					(void)position;
					while(*p == ' ') p++;
					CSequence seq;
					seq.ParseSequence(const_cast<const char**>(&p));

					// If p has not moved we are in trouble and must break out of the loop with an exception
					if (p == p_orig)
					{
						CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
						throw CINETException(CINETException::err_BadParse);
					}
					if (context_update && GetCurrentMbox())
						GetCurrentMbox()->RemoveViewMatches(seq);
				}
				if (*p == ')') p++;
			}
		}
		else if (::strncmpnocase(p, "PARTIAL", 7) == 0 && (p[7] == ' ' || p[7] == 0))
		{
			// RFC 5267 §4.4: PARTIAL (range results/NIL)
			p += 7;
			while(*p == ' ') p++;
			if (*p == '(')
			{
				p++;
				while(*p == ' ') p++;
				unsigned long range_min = ::strtoul(p, &p, 10);
				if (*p == ':') p++;
				unsigned long range_max = ::strtoul(p, &p, 10);
				(void)range_min; (void)range_max;
				while(*p == ' ') p++;
				if (::strncmpnocase(p, "NIL", 3) == 0 && (p[3] == ')' || p[3] == ' ' || p[3] == 0))
					p += 3;
				else if (results)
				{
					CSequence seq;
					seq.ParseSequence(const_cast<const char**>(&p));
					for (CSequence::const_iterator iter = seq.begin(); iter != seq.end(); iter++)
						results->push_back(*iter);
				}
				while(*p && *p != ')') p++;
				if (*p == ')') p++;
			}
		}
		else if (::strncmpnocase(p, "RELEVANCY", 9) == 0 && (p[9] == ' ' || p[9] == 0))
		{
			// RFC 6203 §4: relevancy score list — parse but don't store yet
			p += 9;
			while(*p == ' ') p++;
			if (*p == '(')
				::strmatchbra(&p);
		}
		else
		{
			// Skip unknown keyword and its value
			while(*p && *p != ' ') p++;
			while(*p == ' ') p++;
			if (*p == '(')
				::strmatchbra(&p);
			else if (isdigit((unsigned char)*p))
				::strtoul(p, &p, 10);
		}
	}

	*txt = p;
}

// Get ID from "(id)"
cdstring CIMAPClient::IMAPGetMailboxId(const char* txt)
{
	while (*txt == ' ') txt++;
	if (*txt == '(') txt++;
	const char* start = txt;
	while (*txt && *txt != ')') txt++;
	return cdstring(start, txt - start);
}

// Parse status message
void CIMAPClient::IMAPParseStatus(char** txt)
{
	// Get mbox name
	char* mbox_name = INETParseString(txt);
	if (!mbox_name)
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}
	DecodeMailboxName(mbox_name);

	// Only the ID is wanted, for mailboxes in any list or none
	if (mMailboxIds)
	{
		char* ids = ::strgetbrastr(txt);
		const char* p = ids ? ::strstrnocase(ids, cSTATUS_MAILBOXID) : NULL;
		if (p)
		{
			cdstring id = IMAPGetMailboxId(p + ::strlen(cSTATUS_MAILBOXID));
			if (!id.empty())
				(*mMailboxIds)[mbox_name] = id;
		}
		delete[] mbox_name;
		return;
	}

	// Look for mailbox in list
	CMbox* update = mTargetMbox;
	{
		CMboxList list;
		GetMboxOwner()->FindMbox(mbox_name, list);
		delete[] mbox_name;

		// Only bother with those that have a status info already
		for(CMboxList::iterator iter = list.begin(); iter != list.end(); iter++)
		{
			if (static_cast<CMbox*>(*iter)->HasStatus())
			{
				update = static_cast<CMbox*>(*iter);
				break;
			}
		}
	}

	// Parse out bracket items
	char* q = ::strgetbrastr(txt);

	if (q && update)
	{
		bool changed = false;

		// Counts of an open mailbox come only from its own connection
		bool counts = !update->IsFullOpen();
		bool known = update->HasCounts();
		bool got_recent = false;
		bool got_unseen = false;
		unsigned long old_found = update->GetNumberFound();
		unsigned long old_recent = update->GetNumberRecent();
		unsigned long old_unseen = update->GetNumberUnseen();

		// Loop while q is not empty
		while(*q)
		{
			if (::CheckStrAdv(&q, cSTATUS_MESSAGES))
			{
				// Get a number
				unsigned long msg_num = ::strtoul(q, &q, 10);
				if (counts && (!known || (old_found != msg_num)))
				{
					update->SetNumberFound(msg_num);
					changed = true;
				}
			}
			else if (::CheckStrAdv(&q, cSTATUS_RECENT))
			{
				// Get a number
				unsigned long msg_recent = ::strtoul(q, &q, 10);
				got_recent = true;
				if (counts && (update->GetNumberRecent() != msg_recent))
				{
					update->SetNumberRecent(msg_recent);
					changed = true;
				}
			}
			else if (::CheckStrAdv(&q, cSTATUS_UIDNEXT))
			{
				// Get a number
				unsigned long uid_next = ::strtoul(q, &q, 10);
				if (counts && (update->GetUIDNext() != uid_next))
				{
					update->SetUIDNext(uid_next);
					changed = true;
				}
			}
			else if (::CheckStrAdv(&q, cSTATUS_UIDVALIDITY))
			{
				// Get a number
				unsigned long uid_valid = ::strtoul(q, &q, 10);
				if (counts && (update->GetUIDValidity() != uid_valid))
				{
					update->SetUIDValidity(uid_valid);
					changed = true;
				}
			}
			else if (::CheckStrAdv(&q, cSTATUS_UNSEEN))
			{
				// Get a number
				unsigned long msg_unseen = ::strtoul(q, &q, 10);
				got_unseen = true;
				if (counts && (update->GetNumberUnseen() != msg_unseen))
				{
					update->SetNumberUnseen(msg_unseen);
					changed = true;
				}
			}
			else if (::CheckStrAdv(&q, cSTATUS_DELETED))
			{
				unsigned long msg_deleted = ::strtoul(q, &q, 10);
				if (update->GetStatusDeleted() != msg_deleted)
				{
					update->SetStatusDeleted(msg_deleted);
					changed = true;
				}
			}
			else if (::CheckStrAdv(&q, cSTATUS_SIZE))
			{
				uint64_t size = ::strtoull(q, &q, 10);
				if (update->GetSize() != size)
				{
					update->SetSize(size);
					changed = true;
				}
			}
			else if (::CheckStrAdv(&q, cSTATUS_APPENDLIMIT))
			{
				while(*q && (*q == ' ')) q++;
				if (::strncmpnocase(q, "NIL", 3) == 0)
				{
					update->SetAppendLimit(UINT64_MAX);
					q += 3;
				}
				else
					update->SetAppendLimit(::strtoull(q, &q, 10));
			}
			else if (::CheckStrAdv(&q, cSTATUS_HIGHESTMODSEQ))
			{
				uint64_t hm = ::strtoull(q, &q, 10);
				if (counts && (update->GetHighestModSeq() != hm))
				{
					update->SetHighestModSeq(hm);
					changed = true;
				}
			}
			else if (::CheckStrAdv(&q, cSTATUS_MAILBOXID))
			{
				while(*q && (*q == ' ')) q++;
				if (*q == '(')
				{
					q++;
					const char* start = q;
					while (*q && *q != ')') q++;
					if (q > start)
						update->SetMailboxId(cdstring(start, q - start));
					if (*q == ')') q++;
				}
			}
			// Got an unknown item - just step over it
			else
			{
				// Strip space
				while(*q && (*q == ' ')) q++;

				// Step over tag
				while(*q && (*q != ' ')) q++;

				// Get a number - ignore
				long unknown = ::strtol(q, &q, 10);
			}
		}

		if (counts)
		{
			// IMAP4rev2 and most notifications leave RECENT out: count unseen messages that were added
			if (known && !got_recent)
			{
				unsigned long found = update->GetNumberFound();
				unsigned long unseen = update->GetNumberUnseen();
				unsigned long recent = (found > old_found) ? found - old_found : 0;
				if (got_unseen)
					recent = std::min(recent, (unseen > old_unseen) ? unseen - old_unseen : 0);
				recent += old_recent;
				if (got_unseen)
					recent = std::min(recent, unseen);
				if (recent != old_recent)
				{
					update->SetNumberRecent(recent);
					changed = true;
				}
			}

			// Next check compares with the numbers before it, so must know of changes that came without one
			if (update != mTargetMbox)
				update->AddStatusChange(update->GetNumberRecent() - old_recent, update->GetNumberUnseen() - old_unseen);
		}

		// Force immediate UI update if changed
		if (changed)
			CMailControl::MboxUpdate(update);
	}

} // CIMAPClient::IMAPParseStatus

// Message has gone from current mailbox
void CIMAPClient::IMAPExpungeMessage(unsigned long num)
{
	// Ignore one that cannot exist
	if (!num || (num > GetCurrentMbox()->GetNumberFound()))
		return;

	// RFC 5182: remove expunged message from saved search results
	// and decrement subsequent sequence numbers (EXPUNGE shifts them)
	if (mSearchSaved && !mSavedSearchResults.empty())
	{
		ulvector::iterator pos = std::lower_bound(
			mSavedSearchResults.begin(), mSavedSearchResults.end(), num);
		if (pos != mSavedSearchResults.end() && *pos == num)
			pos = mSavedSearchResults.erase(pos);
		for (; pos != mSavedSearchResults.end(); ++pos)
			--(*pos);
	}

	GetCurrentMbox()->RemoveMessage(num);
}

// Parse VANISHED response (RFC 7162 §3.2.10)
// Format: * VANISHED (EARLIER) <uid-set>
//     or: * VANISHED <uid-set>
void CIMAPClient::IMAPParseVanished(char** txt)
{
	char* p = *txt;
	while (*p == ' ') p++;

	// Check for (EARLIER) tag — historical expunges from QRESYNC SELECT
	bool earlier = ::CheckStrAdv(&p, cEARLIER);

	if (!GetCurrentMbox())
		return;

	// Parse uid-set
	const char* cp = p;
	CSequence vanished;
	if (earlier)
	{
		// May be everything up to the last UID the mailbox ever had
		ulmap uids;
		GetCurrentMbox()->GetUIDMap(uids);
		vanished.ParseSequence(&cp, uids);
	}
	else
		vanished.ParseSequence(&cp);

	// Remove each vanished message
	for(CSequence::const_iterator iter = vanished.begin(); iter != vanished.end(); iter++)
	{
		bool cached = false;
		unsigned long num = GetCurrentMbox()->GetMessageNumberUID(*iter, cached);

		if (earlier)
		{
			// Already left out of the EXISTS count and may never have been seen here
			if (cached)
				GetCurrentMbox()->RemoveMessage(num, false);
		}
		else if (num)
		{
			// Exact number is not known until the UID is cached
			if (!cached)
			{
				mSearchSaved = false;
				mSavedSearchResults.clear();
			}
			IMAPExpungeMessage(num);
		}
	}

	if (!earlier)
	{
		// Real-time expunge: force window reset and update
		mMboxReset = GetCurrentMbox()->IsFullOpen();
		mMboxUpdate = true;
	}
	else
	{
		// Historical: just refresh UI, no sequence number adjustment
		mMboxUpdate = true;
	}

	*txt = const_cast<char*>(cp);
}

// Parse IMAP reply
void CIMAPClient::IMAPParseFetch(char** txt)
{
	char*	p = *txt;
	char*	q = p;

	// Strip off leading space/bracket which must be here
	while (*q == ' ')  q++;

	// No match so exit (must have brackets)
	if (*q!='(')
		return;
	else
		q++;

	// Loop while q is not empty
	while(*q)
	{
		if (::CheckStrAdv(&q, cENVELOPE))
		{
			// Do counter bits here as IMAPParseEnvelope also gets called for message/rfc822 parts
			BumpItemCtr("Status::IMAP::MessageFetch");
			IMAPParseEnvelope(&q);
		}
		else if (::CheckStrAdv(&q, cFLAGS))
			IMAPParseFlags(&q);

		else if (::CheckStrAdv(&q, cUID))
			IMAPParseUID(&q);

		else if (::CheckStrAdv(&q, cMODSEQ))
		{
			while (*q == ' ') q++;
			if (*q == '(') q++;
			uint64_t modseq = ::strtoull(q, &q, 10);
			if (*q == ')') q++;
			if (mCurrent_msg)
			{
				mCurrent_msg->SetModSeq(modseq);
				if (GetCurrentMbox() && modseq > GetCurrentMbox()->GetHighestModSeq())
					GetCurrentMbox()->SetHighestModSeq(modseq);
			}
		}

		else if (::CheckStrAdv(&q, cBINARYSECTION_IN))
			IMAPParseBodySection(&q);

		else if (::CheckStrAdv(&q, cBINARYSIZE_IN))
			IMAPParseBinarySize(&q);

		else if (::CheckStrAdv(&q, cBODYSECTION_IN))
			IMAPParseBodySection(&q);

		else if (::CheckStrAdv(&q, cBODYSTRUCTURE))		// Must come before cBODY
			IMAPParseBody(&q);

		else if (::CheckStrAdv(&q, cBODY))
			IMAPParseBody(&q);

		else if (::CheckStrAdv(&q, cINTERNALDATE))
			IMAPParseInternalDate(&q);

		else if (::CheckStrAdv(&q, cEMAILID))
			IMAPParseEmailId(&q);

		else if (::CheckStrAdv(&q, cTHREADID))
			IMAPParseThreadId(&q);

		else if (::CheckStrAdv(&q, cRFC822HEADER))
			IMAPParseRFC822Header(&q);

		else if (::CheckStrAdv(&q, cRFC822SIZE))
			IMAPParseRFC822Size(&q);

		else if (::CheckStrAdv(&q, cRFC822TEXT))
			IMAPParseRFC822Text(&q);

		// Do this after the others as 'RFC822' is common to some of the above
		else if (::CheckStrAdv(&q,cRFC822))
			IMAPParseRFC822(&q);

		// Got an unknown item - just step over it
		else
			while(*q && (*q != ' ')) q++;

		// Strip off white space and remaining brackets
		while((*q == ' ') || (*q == '\n') || (*q == '\r') || (*q == ')')) q++;
	}

} // CIMAPClient::IMAPParseFetch

// Parse IMAP ENVELOPE reply
void CIMAPClient::IMAPParseEnvelope(char** txt)
{
	char*		p = *txt;
	char*		parsed = NULL;
	CEnvelope*	new_envelope = NULL;
	char*		date = NULL;
	cdstring	subject;
	CAddressList* from_list = NULL;
	CAddressList* sender_list = NULL;
	CAddressList* reply_to_list = NULL;
	CAddressList* to_list = NULL;
	CAddressList* cc_list = NULL;
	CAddressList* bcc_list = NULL;
	char*		in_reply_to = NULL;
	char*		message_id = NULL;

	try {
		// Step over white space & left brackets
		while((*p == ' ') || (*p == '(')) p++;

		// Get date (not owned by envelope)
		date = INETParseString(&p);

		// Get subject (convert from RFC1522)
		subject.steal(INETParseString(&p));
		CRFC822::TextFrom1522(subject);

		// Get from
		from_list = new CAddressList;
		IMAPParseAddressList(&p, from_list);

		// Get sender
		sender_list = new CAddressList;
		IMAPParseAddressList(&p, sender_list);

		// Get reply_to
		reply_to_list = new CAddressList;
		IMAPParseAddressList(&p, reply_to_list);

		// Get to
		to_list = new CAddressList;
		IMAPParseAddressList(&p, to_list);

		// Get ccList
		cc_list = new CAddressList;
		IMAPParseAddressList(&p, cc_list);

		// Get bcc
		bcc_list = new CAddressList;
		IMAPParseAddressList(&p, bcc_list);

		// Get in_reply_to
		in_reply_to = INETParseString(&p);

		// Get message_id
		message_id = INETParseString(&p);

		// Step over remaining white space & right brackets
		while((*p == ' ') || (*p == ')')) p++;
		*txt = p;

		// Successful parse so replace old envelope
		if (mCurrent_msg)
		{
			// If the message is not currently cached, then cache it
			// Since the server will likely only send ENVELOPE's when requested
			// we can assume that we really want to cache it
			// This is particularly important when accessing messages only by UID as the message
			// won't be cached before the UID is known
			if (!mCurrent_msg->IsCached())
				mCurrent_msg->CacheMessage();

			// Create new envelope and give it to message
			new_envelope = new CEnvelope(date, subject, from_list, sender_list, reply_to_list, to_list, cc_list, bcc_list, in_reply_to, message_id);
			SetEnvelope(new_envelope);
		}
		else
		{
			delete from_list;
			delete sender_list;
			delete reply_to_list;
			delete to_list;
			delete cc_list;
			delete bcc_list;
		}

		// Strings not owned
		delete[] date;
		delete[] in_reply_to;
		delete[] message_id;
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		// Clean up
		if (new_envelope)
			delete new_envelope;
		else
		{
			delete from_list;
			delete sender_list;
			delete reply_to_list;
			delete to_list;
			delete cc_list;
			delete bcc_list;
			delete[] in_reply_to;
			delete[] message_id;
		}

		// Always delete date
		delete[] date;

		// Warning this will have left a message without an envelope - dangerous must delete from cache
		if (mCurrent_msg && mCurrent_msg->IsCached())
			GetCurrentMbox()->UncacheMessage(mCurrent_msg->GetMessageNumber());
		mCurrent_msg = NULL;

		// Throw up
		CLOG_LOGRETHROW;
		throw;
	}

} // CIMAPClient::IMAPParseEnvelope

// Parse IMAP style address list
void CIMAPClient::IMAPParseAddressList(char** txt, CAddressList* addr_list)
{
	char*		p = *txt;
	CAddress*	new_addr = NULL;

	// Check for NULL - if found we have an empty address list so just return
	if (::CheckStrAdv(txt, cNIL))
		return;

	try
	{
		// NB IMAPParseAddress takes care of Address lists enclosing brackets

		// Step over space
		while (*p == ' ') p++;

		// Must start with left bracket
		if (*p != '(')
		{
			CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
			throw CINETException(CINETException::err_BadParse);
		}

		// Step over address list left bracket
		p++;

		// An address always starts with left bracket
		while (*p == '(')
		{

			new_addr = new CAddress;

			// Parse address
			IMAPParseAddress(&p, new_addr);

			// Add it to the list if not empty
			if (new_addr->IsEmpty())
				delete new_addr;
			else
				addr_list->push_back(new_addr);
				
			// Must NULL the pointer in case of a throw after exiting the loop
			new_addr = NULL;

			// Step over space
			while (*p == ' ') p++;

		}

		// Address list must end with right bracket
		while (*p == ' ') p++;

		if (*p != ')')
		{
			CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
			throw CINETException(CINETException::err_BadParse);
		}

		// Step over right bracket and return updated ptr
		*txt = ++p;
	}
	catch (...)
	{
		CLOG_LOGCATCH(...);

		// Clean up and throw up
		delete new_addr;

		CLOG_LOGRETHROW;
		throw;
	}

} // CIMAPClient::IMAPParseAddressList

// Parse IMAP style address
void CIMAPClient::IMAPParseAddress(char** txt, CAddress* addr)
{
	char* p = *txt;
	char* q;

	// Step over white space
	while(*p == ' ') p++;

	// Address must start with left bracket (step over)
	if (*p++ != '(')
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	// Get name (decode from RFC1522)
	q = INETParseString(&p);
	addr->SetName(q);
	CRFC822::TextFrom1522(addr->GetName());
	delete[] q;

	// Get adl
	q = INETParseString(&p);
	addr->SetADL(q);
	delete[] q;

	// Get mailbox
	q = INETParseString(&p);
	addr->SetMailbox(q);
	delete[] q;

	// Get host
	q = INETParseString(&p);
	addr->SetHost(q);
	delete[] q;

	// Step over remaining white space
	while(*p == ' ') p++;

	// Check for closing right bracket (step over)
	if (*p++ != ')')
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	// Return updated ptr
	*txt = p;

} // CIMAPClient::IMAPParseAddress

// Parse IMAP BODY/BODYSTRUCTURE reply
void CIMAPClient::IMAPParseBody(char** txt)
{
	char*	p = *txt;

	// Step over white space
	while(*p == ' ') p++;

	// Step over bracket which must be there
	if (*p++ != '(')
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	CAttachment* attach = IMAPParseBodyItem(&p, NULL);

	// Step over remaining white space & right brackets
	while((*p == ' ') || (*p == ')')) p++;
	*txt = p;

	// Successful parse so replace old body
	if (mCurrent_msg && mCurrent_msg->IsCached())
		SetBody(attach);
	else
	{
		delete attach;
		attach = NULL;
	}
}

// Limit on nesting as that is chosen by the sender or server
const unsigned long cMaxBodyDepth = 100;

// Parse IMAP BODY/BODYSTRUCTURE item
CAttachment* CIMAPClient::IMAPParseBodyItem(char** txt, CAttachment* parent)
{
	StValueChanger<unsigned long> _change(mBodyDepth, mBodyDepth + 1);
	if (mBodyDepth > cMaxBodyDepth)
	{
		// Too deep - make this part text/plain
		IMAPSkipBodyItem(txt);
		CAttachment* attach = new CAttachment(parent);
		attach->GetContent().SetContent(eContentText, eContentSubPlain);
		return attach;
	}

	char* p = *txt;

	// Step over white space
	while(*p == ' ') p++;

	// Look for bracket => multi - recurse
	if (*p == '(')
	{
		// Got a multipart attachment - create new and add to parent
		CAttachment* multipart = new CAttachment(parent);
		multipart->GetContent().SetContent(eContentMultipart, eContentSubMixed);

		do
		{
			// Step over left bracket
			p++;

			// Recurse
			IMAPParseBodyItem(&p, multipart);

			// Step over remaining white space & right brackets
			while((*p == ' ') || (*p == ')')) p++;

			// Check for another multipart item

		} while(*p == '(');

		// Get multipart subtype
		char* parsed = INETParseString(&p);
		multipart->GetContent().SetContentSubtype(parsed);
		delete[] parsed;	// Not owned by content

		// Look for extended items
		if (*p == ' ')
		{
			p++;

			switch(mVersion)
			{
			case eIMAP2bis:
			default:
				// Look for body extension
				IMAPParseBodyExtension(&p, multipart->GetContent());
				break;

			case eIMAP4:
				// Get parameter
				IMAPParseBodyParameter(&p, multipart->GetContent(), true, false);

				// Rest are optional
				if (*p == ' ')
				{
					p++;

					// Look for body extension
					IMAPParseBodyExtension(&p, multipart->GetContent());
				}
				break;

			case eIMAP4rev2:
			case eIMAP4rev1:
				// Get parameter
				IMAPParseBodyParameter(&p, multipart->GetContent(), true, false);

				// Rest are optional
				if (*p == ' ')
				{
					p++;

					// Get disposition
					IMAPParseBodyDisposition(&p, multipart->GetContent());

					// Optional
					if (*p == ' ')
					{
						p++;

						// Get language - ignore for now
						IMAPParseBodyLanguage(&p, multipart->GetContent());

						// Optional
						if (*p == ' ')
						{
							p++;

							// Look for body extension
							IMAPParseBodyExtension(&p, multipart->GetContent());
						}
					}
				}
				break;
			}
		}

		// Set to next bit
		*txt = p;

		return multipart;
	}

	// Parse non-multipart item
	else
	{
		// Got a single attachment - create new and add to parent
		CAttachment* attach = IMAPParseBodyContent(txt);
		if (parent)
			parent->AddPart(attach);
		return attach;
	}
}

// Step over IMAP BODY/BODYSTRUCTURE item up to its closing bracket
void CIMAPClient::IMAPSkipBodyItem(char** txt)
{
	char* p = *txt;
	unsigned long depth = 0;

	while(*p && (depth || (*p != ')')))
	{
		if (*p == '(')
		{
			depth++;
			p++;
		}
		else if (*p == ')')
		{
			depth--;
			p++;
		}
		else if (*p == ' ')
			p++;
		else
		{
			// Parse it as it may be a literal
			char* p_orig = p;
			char* parsed = INETParseString(&p);
			bool stuck = !parsed && (p == p_orig);
			delete[] parsed;

			// If p has not moved we are in trouble and must break out of the loop with an exception
			if (stuck)
			{
				CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
				throw CINETException(CINETException::err_BadParse);
			}
		}
	}

	// Set to next bit
	*txt = p;
}

// Parse IMAP BODY/BODYSTRUCTURE content
CAttachment* CIMAPClient::IMAPParseBodyContent(char** txt)
{
	cdstring parsed;
	char* p = *txt;
	CMIMEContent temp_content;

	// Get type
	parsed.steal(INETParseString(&p));
	temp_content.SetContentType(parsed);

	// Get subtype
	parsed.steal(INETParseString(&p));
	temp_content.SetContentSubtype(parsed);

	// Get parameter
	IMAPParseBodyParameter(&p, temp_content, true, false);

	// Have enough info to create the attachment now
	CAttachment* attach = CAttachment::CreateAttachment(temp_content);
	CMIMEContent& content = attach->GetContent();

	// Get id
	parsed.steal(INETParseString(&p));
	content.SetContentId(parsed);

	// Get description (can be 1522 encoded)
	parsed.steal(INETParseString(&p));
	CRFC822::TextFrom1522(parsed);
	content.SetContentDescription(parsed);

	// Get encoding
	parsed.steal(INETParseString(&p));
	content.SetTransferEncoding(parsed);
	content.SetTransferMode(eMIMEMode);

	// Get size
	parsed.steal(INETParseString(&p));
	content.SetContentSize(parsed);

	// Look for extra bits
	switch(content.GetContentType())
	{
		case eContentMessage:
			// Only for RFC822's
			if (content.GetContentSubtype() == eContentSubRFC822 ||
				content.GetContentSubtype() == eContentSubGlobal)
			{
				// Create a new sub-message for this type
				// Sub-message will be created with its cache
				CMessage* sub_message = (mCurrent_msg && mCurrent_msg->IsCached()) ? new CMessage(mCurrent_msg) : NULL;

				// Save current message, and set to new one
				CMessage* save = mCurrent_msg;
				mCurrent_msg = sub_message;

				// Set size based on body octets
				if (sub_message)
					sub_message->SetSize(content.GetContentSize());

#define ASIP_FIX
#ifdef ASIP_FIX
				// Look for terminating bracket (missing ENVELOPE & BODY)
				// NB Servers may treat message/global as an ordinary part that does not have these
				const char* q = p;
				while(*q == ' ') q++;
				if ((*q != ')') && ((content.GetContentSubtype() == eContentSubRFC822) || (*q == '(')))
				{
#endif

				// Read in envelope and body into sub-message
				IMAPParseEnvelope(&p);
				IMAPParseBody(&p);
				delete[] INETParseString(&p);	// Forget body line size
#ifdef ASIP_FIX
				}
				else if (sub_message)
				{
					// Set blank envelope and body for corrupt message/rfc822 part
					SetEnvelope(new CEnvelope);
					SetBody(new CAttachment);
				}
#endif

				// Restore current message
				mCurrent_msg = save;

				// Give sub-message to attachment
				if (sub_message)
					attach->SetMessage(sub_message);
			}
			break;

		case eContentText:
			// Discard line size
			delete[] INETParseString(&p);
			break;

		default:
			;
	}

	// Look for extended items
	if (*p == ' ')
	{
		p++;

		// Get md5 - ignore
		delete[] INETParseString(&p);

		switch(mVersion)
		{
		case eIMAP2bis:
		case eIMAP4:
		default:
			// Look for body extension
			IMAPParseBodyExtension(&p, content);
			break;

		case eIMAP4rev2:
		case eIMAP4rev1:
			// Optional
			if (*p == ' ')
			{
				p++;

				// Get disposition
				IMAPParseBodyDisposition(&p, content);

				// Optional
				if (*p == ' ')
				{
					p++;

					// Get language - ignore for now
					IMAPParseBodyLanguage(&p, content);

					// Optional
					if (*p == ' ')
					{
						p++;

						// Look for body extension
						IMAPParseBodyExtension(&p, content);
					}
				}
			}
			break;
		}
	}

	// Set to next bit
	*txt = p;

	return attach;
}

// Parse IMAP body_fld_param
void CIMAPClient::IMAPParseBodyParameter(char** txt, CMIMEContent& content, bool is_content, bool is_disposition)
{
	char* p = *txt;

	// Step over white space
	while(*p == ' ') p++;

	// Look for bracket => parameter values
	if (*p == '(')
	{
		p++;	// Start (

		// Wait for termination
		while(*p && (*p != ')'))
		{
			char* p_orig = p;

			// Parse out two strings
			char* parsed1 = INETParseString(&p);
			char* parsed2 = INETParseString(&p);

			// These must be present
			if (parsed1 && parsed2)
			{
				if (is_content)
					content.SetContentParameter(parsed1, parsed2);
				else if (is_disposition)
					content.SetContentDispositionParameter(parsed1, parsed2);
				
				// If we got something then the pointer did move, however if there was a literal
				// the new pointer may be the same as the old due to buffer refresh after the literal,
				// so we need to force the pointer change test to show a change.
				p_orig = NULL;
			}
			
			delete[] parsed1;	// Not owned by content
			delete[] parsed2;	// Not owned by content

			// Step over space
			while(*p == ' ') p++;
			
			// If p has not moved we are in trouble and must break out of the loop with an exception
			if (p == p_orig)
			{
				CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
				throw CINETException(CINETException::err_BadParse);
			}
		}

		if (*p) p++;	// End )
	}
	else

		// Must have NIL string
		delete[] INETParseString(&p);

	// Set to next bit
	*txt = p;
}

// Parse IMAP body_fld_dsp
void CIMAPClient::IMAPParseBodyDisposition(char** txt, CMIMEContent& content)
{
	char* p = *txt;

	// Punt space, look for sexpression list
	while(*p == ' ') p++;
	if (*p == '(')
	{
		p++;	// Start (

		// Get disposition string
		char* parsed = INETParseString(&p);
		content.SetContentDisposition(parsed);
		delete[] parsed;	// Not owned by content

		// Get parameter - will ignore for now
		IMAPParseBodyParameter(&p, content, false, true);

		if (*p) p++;	// End )
	}
	else
		// Must have NIL string
		delete[] INETParseString(&p);

	// Set to next bit
	*txt = p;
}

// Parse IMAP body_fld_lang
void CIMAPClient::IMAPParseBodyLanguage(char** txt, CMIMEContent& content)
{
	char* p = *txt;

	// Punt space, look for sexpression list
	while(*p == ' ') p++;
	if (*p == '(')
	{
		p++;	// Start (
		while(*p && (*p != ')'))
		{
			char* p_orig = p;

			// Must have string
			delete[] INETParseString(&p);

			// Step over space
			while(*p == ' ') p++;
			
			// If p has not moved we are in trouble and must break out of the loop with an exception
			if (p == p_orig)
			{
				CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
				throw CINETException(CINETException::err_BadParse);
			}
		}
		if (*p) p++;	// End )
	}
	else
		// Must have nstring
		delete[] INETParseString(&p);

	// Set to next bit
	*txt = p;
}

// Parse IMAP body_fld_extension
void CIMAPClient::IMAPParseBodyExtension(char** txt, CMIMEContent& content)
{
	StValueChanger<unsigned long> _change(mBodyDepth, mBodyDepth + 1);
	if (mBodyDepth > cMaxBodyDepth)
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	char* p = *txt;

	// Punt space, look for end
	if (*p == '(')
	{
		p++;	// Start (
		while(*p && (*p != ')'))
		{
			char* p_orig = p;

			IMAPParseBodyExtension(&p, content);
			while(*p == ' ') p++;
			
			// If p has not moved we are in trouble and must break out of the loop with an exception
			if (p == p_orig)
			{
				CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
				throw CINETException(CINETException::err_BadParse);
			}
		}
		if (*p) p++;	// End )
	}
	else
		// Must have nstring / number
		delete[] INETParseString(&p);

	// Set to next bit
	*txt = p;
}

// Parse IMAP BODY[#] reply
void CIMAPClient::IMAPParseBodySection(char** txt)
{
	char* p = *txt;

	// Bump the counter
	BumpItemCtr("Status::IMAP::MessageFetch");

	// Look for HEADER
	if (::CheckStrAdv(&p, cBODYHEADER) ||
		::CheckStrAdv(&p, cBODYHEADERFIELDS) ||
		::CheckStrAdv(&p, cBODYHEADERFIELDSNOT))
	{
		IMAPParseBodySectionHeader(&p);
	}
	else
	{
		// Look for end bracket, error if not there
		char* q = ::strchr(p, ']');
		if (!q)
		{
			CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
			throw CINETException(CINETException::err_BadParse);
		}

		// Terminate and advance
		*q++ = '\0';

		// Do not parse section spec as we assume we're getting the section we requested

		// Look for possible partial fetch
		if (*q == '<')
		{
			// Punt over partial fetch item
			while(*q && (*q != '>')) q++;
			if (*q == '>') q++;
		}

		// Advance to actual text and read it in
		*txt = q;
		INETParseStringStream(txt);
	}
}

void CIMAPClient::IMAPParseBinarySize(char** txt)
{
	char* p = *txt;
	char* q = ::strchr(p, ']');
	if (q)
	{
		q++;
		*txt = q;
	}
	while(**txt == ' ') (*txt)++;
	::strtoul(*txt, txt, 10);
}

// Parse IMAP BODY[HEADER.XXX] reply
void CIMAPClient::IMAPParseBodySectionHeader(char** txt)
{
	char* p = *txt;

	// Look for end bracket, error if not there
	char* q = ::strchr(p, ']');
	if (!q)
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	// Terminate and advance
	*q++ = '\0';

	// Do not parse section spec as we assume we're getting the section we requested

	// Look for possible partial fetch
	if (*q == '<')
	{
		// Punt over partial fetch item
		while(*q && (*q != '>')) q++;
		if (*q == '>') q++;
	}

	// Advance to actual text and read it in
	*txt = q;
	p = INETParseString(txt);

	// Filter out <LF>s
	if (p)
	{
		::FilterEndls(p);

		// Add text to current message
		if (mCurrent_msg && mCurrent_msg->IsCached())
			mCurrent_msg->SetHeader(p);
	}
}

// Parse IMAP FLAGS reply
void CIMAPClient::IMAPParseFlags(char** txt)
{

	// Look for bracket
	char* p = ::strmatchbra(txt);
	if (!p)
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	SBitFlags new_flags(NMessage::eNone);

	while(p && *p)
	{

		// Look for all posibilities
		if (CheckStrAdv(&p,cFLAGRECENT))
			new_flags.Set(NMessage::eRecent);

		else if (CheckStrAdv(&p,cFLAGANSWERED))
			new_flags.Set(NMessage::eAnswered);

		else if (CheckStrAdv(&p,cFLAGFLAGGED))
			new_flags.Set(NMessage::eFlagged);

		else if (CheckStrAdv(&p,cFLAGDELETED))
			new_flags.Set(NMessage::eDeleted);

		else if (CheckStrAdv(&p,cFLAGSEEN))
			new_flags.Set(NMessage::eSeen);

		else if (CheckStrAdv(&p,cFLAGDRAFT))
			new_flags.Set(NMessage::eDraft);

		else if (CheckStrAdv(&p,cFLAGMDNSENT))
			new_flags.Set(NMessage::eMDNSent);

		else if (CheckStrAdv(&p,cFLAGFORWARDED))
			new_flags.Set(NMessage::eForwarded);

		else if (CheckStrAdv(&p,cFLAGIMPORTANT))
			new_flags.Set(NMessage::eImportant);

		else if (CheckStrAdv(&p,cFLAGJUNK))
			new_flags.Set(NMessage::eJunk);

		else if (CheckStrAdv(&p,cFLAGNOTJUNK))
			new_flags.Set(NMessage::eNotJunk);

		else if (CheckStrAdv(&p,cFLAGPHISHING))
			new_flags.Set(NMessage::ePhishing);

		else if (CheckStrAdv(&p,cFLAGSUBMITPENDING))
			new_flags.Set(NMessage::eSubmitPending);

		else if (CheckStrAdv(&p,cFLAGSUBMITTED))
			new_flags.Set(NMessage::eSubmitted);

		else
		{
			// Check for labels
			bool got_label = false;
			for(unsigned int i = 0; i < NMessage::eMaxLabels; i++)
			{
				if (CheckStrAdv(&p, CPreferences::sPrefs->mIMAPLabels.GetValue()[i]))
				{
					new_flags.Set(static_cast<NMessage::EFlags>(NMessage::eLabel1 << i));
					got_label = true;
					break;
				}
			}

			// Unknown flag - ignore
			if (!got_label)
			{
				while(*p == ' ') p++;
				p = ::strpbrk(p,SPACE);
			}
		}
	}

	// RFC 9051 §2.3.2: $Junk and $NotJunk are mutually exclusive.
	// If both set, treat as if none are set.
	if (new_flags.IsSet(NMessage::eJunk) && new_flags.IsSet(NMessage::eNotJunk))
	{
		new_flags.Set(NMessage::eJunk, false);
		new_flags.Set(NMessage::eNotJunk, false);
	}

	// Change flags on cached message - only update if changed
	if (mCurrent_msg && mCurrent_msg->SetFlags(new_flags))
	{
		// Skip per-message UI notification during bulk fetch.
		// A full table refresh happens after the bulk operation completes.
		// Single message fetches (item total of one) get no such refresh, and
		// a non-PEEK body fetch sets \Seen implicitly, so they must notify.
		if (mItemTotal <= 1)
		{
			// Must prevent visual hierarchy throwing an exception
			try
			{
				CMailControl::MessageChanged(mCurrent_msg);
			}
			catch (...)
			{
				CLOG_LOGCATCH(...);
			}
		}
		mMboxUpdate = true;
	}

} // CIMAPClient::IMAPParseFlags

// Parse IMAP INTERNALDATE reply
void CIMAPClient::IMAPParseInternalDate(char** txt)
{
	// Ignore this
	char* p = ::strgetquotestr(txt);

	if (!p)
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	// Only the date is wanted
	if (mInternalDates)
	{
		time_t date = 0;
		long zone = 0;
		CRFC822::SetDate(p, date, zone);
		(*mInternalDates)[mFetchNum] = CRFC822::GetUTCDate(date, zone);
	}

	// Set messages size
	else if (mCurrent_msg && mCurrent_msg->IsCached())
		mCurrent_msg->SetInternalDate(p);

} // CIMAPClient::IMAPParseInternalDate

// Parse IMAP EMAILID reply (RFC 8474)
// Format: EMAILID (objectid)
void CIMAPClient::IMAPParseEmailId(char** txt)
{
	while (**txt == ' ') (*txt)++;
	if (**txt == '(')
	{
		(*txt)++;
		const char* start = *txt;
		while (**txt && **txt != ')') (*txt)++;
		if (*txt > start && mCurrent_msg)
			mCurrent_msg->SetEmailId(cdstring(start, *txt - start));
		if (**txt == ')') (*txt)++;
	}
}

// Parse IMAP THREADID reply (RFC 8474)
// Format: THREADID (objectid) | THREADID NIL
void CIMAPClient::IMAPParseThreadId(char** txt)
{
	while (**txt == ' ') (*txt)++;
	if (::strncmpnocase(*txt, "NIL", 3) == 0 &&
		((*txt)[3] == ' ' || (*txt)[3] == ')' || (*txt)[3] == 0))
	{
		*txt += 3;
		if (mCurrent_msg)
			mCurrent_msg->SetThreadId(cdstring::null_str);
		return;
	}
	if (**txt == '(')
	{
		(*txt)++;
		const char* start = *txt;
		while (**txt && **txt != ')') (*txt)++;
		if (*txt > start && mCurrent_msg)
			mCurrent_msg->SetThreadId(cdstring(start, *txt - start));
		if (**txt == ')') (*txt)++;
	}
}

// Parse IMAP UID reply
void CIMAPClient::IMAPParseUID(char** txt)
{
	// Get a number
	unsigned long uid = ::strtoul(*txt, txt, 10);

	// Set messages size
	if (mCurrent_msg)
		mCurrent_msg->SetUID(uid);

} // CIMAPClient::IMAPParseRFC822Size

// Parse IMAP RFC822 reply
void CIMAPClient::IMAPParseRFC822(char** txt)
{
	// Parse to stream
	INETParseStringStream(txt);

} // CIMAPClient::IMAPParseRFC822

// Parse IMAP RFC822.HEADER reply
void CIMAPClient::IMAPParseRFC822Header(char** txt)
{
	// Get a string
	char* p = INETParseString(txt);

	// Filter out <LF>s
	if (p)
	{
		::FilterEndls(p);

		// Add text to current message
		if (mCurrent_msg && mCurrent_msg->IsCached())
			mCurrent_msg->SetHeader(p);
	}

} // CIMAPClient::IMAPParseRFC822Header

// Parse IMAP RFC822.SIZE reply
void CIMAPClient::IMAPParseRFC822Size(char** txt)
{
	// Get a number (RFC 9051 allows number64 — up to 63-bit)
	unsigned long msg_size = ::strtoull(*txt, txt, 10);

	// Set messages size
	if (mCurrent_msg && mCurrent_msg->IsCached())
		mCurrent_msg->SetSize(msg_size);

} // CIMAPClient::IMAPParseRFC822Size

// Parse IMAP RFC822.TEXT reply
void CIMAPClient::IMAPParseRFC822Text(char** txt)
{
	// Parse to stream
	INETParseStringStream(txt);

} // CIMAPClient::IMAPParseRFC822Text

#pragma mark ____________________________SORT/THREAD Responses

// Parse SORT list
void CIMAPClient::IMAPParseSort(char** txt)
{
	// Add search results to mailbox
	unsigned long msg_num = ::strtoul(*txt, txt, 10);
	while(msg_num && *txt && **txt && (**txt != '\r'))	// NB msgnum == 0 => error
	{
		if (mCurrentResults)
			mCurrentResults->push_back(msg_num);
		msg_num = ::strtoul(*txt, txt, 10);
	}

	// Check for trailing number
	if (msg_num && mCurrentResults)
		mCurrentResults->push_back(msg_num);
}

// Parse THREAD list
void CIMAPClient::IMAPParseThread(char** txt)
{
	char* p = *txt;
	if (!*p)
		return;
	while(isspace(*p)) p++;
	if (*p != '(')
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	// Parse it into results (starts at depth 0)
	IMAPParseThreadItem(&p, 0);
}

// Limit on nesting of brackets as that is chosen by the server
const unsigned long cMaxThreadNesting = 1000;

// Parse IMAP THREAD reply
void CIMAPClient::IMAPParseThreadItem(char** txt, unsigned long depth)
{
	StValueChanger<unsigned long> _change(mBodyDepth, mBodyDepth + 1);
	if (mBodyDepth > cMaxThreadNesting)
	{
		CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
		throw CINETException(CINETException::err_BadParse);
	}

	// Punt over paren
	char* p = *txt;

	while(*p == '(')
	{
		// Punt over paren
		p++;
		while(isspace(*p)) p++;

		// Look for nest
		if (*p == '(')
		{
			// Must add a fake item here
			if (mThreadResults)
				mThreadResults->push_back(threadvector::value_type(0, depth));

			// Now parse child items
			IMAPParseThreadItem(&p, depth + 1);

			// Punt over trailing ')'
			if (*p == ')') p++;
		}
		else if (isdigit(*p))
		{
			// Get first number
			unsigned long msg_num = ::strtoul(p, &p, 10);
			if (!msg_num)
			{
				CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
				throw CINETException(CINETException::err_BadParse);
			}
			
			// Add this as the root item for sub-thread
			if (mThreadResults)
				mThreadResults->push_back(threadvector::value_type(msg_num, depth));

			unsigned long working_depth = depth;
			while(isspace(*p)) p++;
			while(*p && (*p != ')'))
			{
				// Check for nested item
				if (isdigit(*p))
				{
					// More levels than the limit are shown at the last one
					if (working_depth < cMaxThreadNesting)
						working_depth++;

					msg_num = ::strtoul(p, &p, 10);
					if (!msg_num)
					{
						CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
						throw CINETException(CINETException::err_BadParse);
					}
					
					// Add this as the root item for sub-thread
					if (mThreadResults)
						mThreadResults->push_back(threadvector::value_type(msg_num, working_depth));
				}
				else if (*p == '(')
				{
					// Parse it into results
					IMAPParseThreadItem(&p, working_depth + 1);
				}
				else
				{
					CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
					throw CINETException(CINETException::err_BadParse);
				}
				while(isspace(*p)) p++;
			}
			if (*p == ')') p++;
		}
		else
		{
			CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
			throw CINETException(CINETException::err_BadParse);
		}
		while(isspace(*p)) p++;
	}
	
	*txt = p;
}

#pragma mark ____________________________ACL Responses

// Parse ACL list
void CIMAPClient::IMAPParseACL(char** txt)
{
	// Get mbox name (not used)
	delete[] INETParseString(txt);

	// Add each uid/rights pair to ACL list in mailbox
	char* uid = NULL;
	while(*txt && ((uid = INETParseString(txt)) != NULL))
	{
		// Get rights
		char* rights = INETParseString(txt);

		// Create ACL
		CMboxACL acl;
		acl.SetUID(uid);
		acl.SetRights(rights);

		// Give it to mailbox
		if (mTargetMbox)
			mTargetMbox->AddACL(&acl);

		delete[] uid;
		delete[] rights;
	}

} // CIMAPClient::IMAPParseQuota

// Parse ACL list rights
void CIMAPClient::IMAPParseListRights(char** txt)
{
	// Get mbox name (not used)
	delete[] INETParseString(txt);

	// Get uid (not used)
	char* uid = INETParseString(txt);
	delete[] uid;

	// Parse remainder of line
	char* allowed = *txt;
	if (mACL)
		mACL->SetAllowedRights(allowed);

	// Bump to end of line
	while(**txt) (*txt)++;

} // CIMAPClient::IMAPParseQuota

// Parse ACL user rights
void CIMAPClient::IMAPParseMyRights(char** txt)
{
	// Get mbox name (not used)
	delete[] INETParseString(txt);

	// Get rights
	char* rights = INETParseString(txt);

	// Create temp ACL
	CMboxACL temp;
	temp.SetRights(rights);
	delete[] rights;

	// Copy parsed rights into mailbox
	if (mTargetMbox)
		mTargetMbox->SetMyRights(temp.GetRights());

} // CIMAPClient::IMAPParseQuota

#pragma mark ____________________________QUOTA Responses

// Parse quota message
void CIMAPClient::IMAPParseQuota(char** txt)
{
	// Get quotaroot name and items
	char* qroot = INETParseString(txt);
	char* quota = ::strgetbrastr(txt);

	// Create quotaroot in mbox and reparse
	CQuotaRoot root(qroot ? qroot : "<<QUOTA>>");
	delete[] qroot;
	root.ParseList(quota);

	// Add to list
	GetMboxOwner()->AddQuotaRoot(&root);

} // CIMAPClient::IMAPParseQuota

// Parse quotaroot message
void CIMAPClient::IMAPParseQuotaRoot(char** txt)
{
	// Get mailbox name
	char* mbox_name = INETParseString(txt);
	DecodeMailboxName(mbox_name);

	// Must match mailbox names to be safe
	bool matched = mTargetMbox && (mTargetMbox->GetName() == mbox_name);
	delete[] mbox_name;

	// Add each root to target mailbox if matched
	char* root = NULL;
	while(*txt && **txt && (**txt != ')'))
	{
		// NB Root may be empty string
		root = INETParseListString(txt);
		if (matched)
			mTargetMbox->AddQuotaRoot(root ? root : "<<QUOTA>>");
		delete[] root;
	}

} // CIMAPClient::IMAPParseQuotaRoot

#pragma mark ____________________________NAMEPSPACE Responses

// Parse IMAP NAMESPACE reply
void CIMAPClient::IMAPParseNamespace(char** txt)
{
	// Ignore if no data stotre set
	if (!mNamespace)
		return;

	char* p = *txt;

	// Do each section
	for(int i = CMboxProtocol::ePersonal; i <= CMboxProtocol::ePublic; i++)
		IMAPParseNamespaceItem(&mNamespace->mItems[i], &p);
}

// Parse IMAP NAMESPACE item
void CIMAPClient::IMAPParseNamespaceItem(cdstrpairvect* names, char** txt)
{
	char* p = *txt;

	// Punt spaces
	while(*p && (*p == ' ')) p++;

	// Check for NULL - if found we have an empty address list so just return
	if (::CheckStrAdv(&p, cNIL))
	{
		*txt = p;
		return;
	}

	// Must be bracket
	p++;

	// Look for multiple items (...)(...)...
	while(*p == '(')
	{
		p++;

		// Get name and hierarchy character
		char* q = INETParseString(&p);

		// Decode modified UTF-7 (not needed when UTF-8 is active or rev2)
		DecodeMailboxName(q);

		// Punt spaces
		while(*p == ' ') p++;

		// Check for NULL
		char* r = NULL;
		if (!::CheckStrAdv(&p, cNIL))
			r = ::strgetquotestr(&p);

		// Add to list
		names->push_back(cdstrpairvect::value_type((q ? q : cdstring::null_str.c_str()), (r ? r : cdstring::null_str.c_str())));
		delete[] q;

		// Step over remaining white space
		while(*p == ' ') p++;

		// Look for extension
		if (*p != ')')
		{
			// atom SP (string *SP string)

			// Read atom to nowhere
			q = INETParseString(&p);
			delete[] q;

			// Punt to bracket
			while(*p == ' ') p++;

			if (*p == '(')
			{
				p++;
				while(*p && (*p != ')'))
				{
					char* p_orig = p;

					q = INETParseString(&p);
					delete[] q;
					while(*p == ' ') p++;
					
					// If p has not moved we are in trouble and must break out of the loop with an exception
					if (p == p_orig)
					{
						CLOG_LOGTHROW(CINETException, CINETException::err_BadParse);
						throw CINETException(CINETException::err_BadParse);
					}
				}
				p++;
			}
		}

		// Punt past item ')'
		p++;
	}

	// Punt past end ')'
	if (*p == ')')
		p++;

	*txt = p;
}

#pragma mark ____________________________RFC 5255 Responses

// Parse RFC 5255 LANGUAGE reply
// Format: * LANGUAGE (lang-tag *(SP lang-tag))
// Single tag = active language changed; multiple tags = enumeration only (§3.3)
void CIMAPClient::IMAPParseLanguage(char** txt)
{
	while (**txt == ' ') (*txt)++;

	if (**txt != '(')
		return;

	(*txt)++;

	cdstring first_tag;
	unsigned long count = 0;
	while (**txt && **txt != ')')
	{
		while (**txt == ' ') (*txt)++;
		if (**txt == ')')
			break;

		char* tag = INETParseListString(txt);
		if (tag)
		{
			if (count == 0)
				first_tag = tag;
			count++;
			delete[] tag;
		}

		while (**txt == ' ') (*txt)++;
	}

	if (**txt == ')')
		(*txt)++;

	// Single tag means language was set; multiple tags is an enumeration
	if (count == 1)
		mActiveLanguage = first_tag;
}

// Parse RFC 5255 COMPARATOR reply
// Format: * COMPARATOR comp-sel [SP "(" comp-id *(SP comp-id) ")"]
void CIMAPClient::IMAPParseComparator(char** txt)
{
	while (**txt == ' ') (*txt)++;

	char* comp = INETParseString(txt);
	if (comp)
	{
		mActiveComparator = comp;
		delete[] comp;
	}

	while (**txt == ' ') (*txt)++;

	if (**txt == '(')
	{
		(*txt)++;
		while (**txt && **txt != ')')
		{
			while (**txt == ' ') (*txt)++;
			if (**txt == ')')
				break;

			char* avail = INETParseListString(txt);
			delete[] avail;

			while (**txt == ' ') (*txt)++;
		}
		if (**txt == ')')
			(*txt)++;
	}
}

// URLAUTH (RFC 4467, RFC 5524, RFC 5593)

// GENURLAUTH "url-rump" mechanism ["url-rump" mechanism ...]
void CIMAPClient::_GenUrlAuth(const cdstrvect& rump_urls,
							  const cdstring& mechanism,
							  cdstrvect* results)
{
	if (!mHasUrlAuth)
		return;

	mGenUrlAuthResults = results;

	try
	{
		INETStartSend("Status::IMAP::GenUrlAuth", "Error::IMAP::OSErrGenUrlAuth", "Error::IMAP::NoBadGenUrlAuth");
		INETSendString(cGENURLAUTH);

		for (cdstrvect::const_iterator iter = rump_urls.begin();
			 iter != rump_urls.end(); iter++)
		{
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(*iter, eQueueProcess);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(mechanism, eQueueNoFlags);
		}

		INETFinishSend();

		mGenUrlAuthResults = NULL;
	}
	catch(...)
	{
		CLOG_LOGCATCH(...);
		mGenUrlAuthResults = NULL;
		CLOG_LOGRETHROW;
		throw;
	}
}

// URLFETCH "url-full" ["url-full" ...]  (RFC 4467 simple form)
void CIMAPClient::_UrlFetch(const cdstrvect& urls,
							SUrlFetchResults* results)
{
	if (!mHasUrlAuth)
		return;

	mUrlFetchResults = results;

	try
	{
		INETStartSend("Status::IMAP::UrlFetch", "Error::IMAP::OSErrUrlFetch", "Error::IMAP::NoBadUrlFetch");
		INETSendString(cURLFETCH);

		for (cdstrvect::const_iterator iter = urls.begin();
			 iter != urls.end(); iter++)
		{
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(*iter, eQueueProcess);
		}

		INETFinishSend();

		mUrlFetchResults = NULL;
	}
	catch(...)
	{
		CLOG_LOGCATCH(...);
		mUrlFetchResults = NULL;
		CLOG_LOGRETHROW;
		throw;
	}
}

// URLFETCH ("url" BINARY BODYPARTSTRUCTURE) [...]  (RFC 5524 extended form)
void CIMAPClient::_UrlFetchExtended(const cdstrvect& urls,
									bool want_binary,
									bool want_bodypartstructure,
									SUrlFetchResults* results)
{
	if (!mHasUrlAuth)
		return;

	mUrlFetchResults = results;

	try
	{
		INETStartSend("Status::IMAP::UrlFetch", "Error::IMAP::OSErrUrlFetch", "Error::IMAP::NoBadUrlFetch");
		INETSendString(cURLFETCH);

		for (cdstrvect::const_iterator iter = urls.begin();
			 iter != urls.end(); iter++)
		{
			INETSendString(" (", eQueueNoFlags);
			INETSendString(*iter, eQueueProcess);

			if (want_binary)
				INETSendString(" BINARY", eQueueNoFlags);
			else
				INETSendString(" BODY", eQueueNoFlags);

			if (want_bodypartstructure)
				INETSendString(" BODYPARTSTRUCTURE", eQueueNoFlags);

			INETSendString(")", eQueueNoFlags);
		}

		INETFinishSend();

		mUrlFetchResults = NULL;
	}
	catch(...)
	{
		CLOG_LOGCATCH(...);
		mUrlFetchResults = NULL;
		CLOG_LOGRETHROW;
		throw;
	}
}

// RESETKEY [mailbox [mechanism ...]]  (RFC 4467)
void CIMAPClient::_ResetKey(const cdstring& mailbox,
							const cdstrvect* mechanisms)
{
	if (!mHasUrlAuth)
		return;

	try
	{
		INETStartSend("Status::IMAP::ResetKey", "Error::IMAP::OSErrResetKey", "Error::IMAP::NoBadResetKey");
		INETSendString(cRESETKEY);

		if (!mailbox.empty())
		{
			cdstring wd_name = mailbox;
			EncodeMailboxName(wd_name);
			INETSendString(cSpace, eQueueNoFlags);
			INETSendString(wd_name, eQueueProcess);

			if (mechanisms)
			{
				for (cdstrvect::const_iterator iter = mechanisms->begin();
					 iter != mechanisms->end(); iter++)
				{
					INETSendString(cSpace, eQueueNoFlags);
					INETSendString(*iter, eQueueNoFlags);
				}
			}
		}

		INETFinishSend();

		IMAPParseUrlMech();
	}
	catch(...)
	{
		CLOG_LOGCATCH(...);
		CLOG_LOGRETHROW;
		throw;
	}
}

// Parse [URLMECH INTERNAL ...] from tagged OK response (RFC 4467 §BASE.7.1)
void CIMAPClient::IMAPParseUrlMech()
{
	if (!mLastResponse.FindTagged(cURLMECH))
		return;

	mUrlMechanisms.clear();

	const cdstring& tagged = mLastResponse.GetTagged();
	const char* p = ::strstrnocase(tagged, cURLMECH);
	if (!p)
		return;

	p += ::strlen(cURLMECH);

	// Parse space-delimited mechanism names until ']'
	while (*p && *p != ']')
	{
		while (*p == ' ') p++;
		if (*p == ']' || !*p)
			break;

		const char* start = p;
		while (*p && *p != ' ' && *p != ']' && *p != '=')
			p++;

		cdstring mech(start, p - start);
		mUrlMechanisms.push_back(mech);

		// Skip optional mechanism-specific data (mech=base64data)
		if (*p == '=')
		{
			p++;
			while (*p && *p != ' ' && *p != ']')
				p++;
		}
	}
}

// Parse GENURLAUTH response: * GENURLAUTH "url" ["url" ...]
void CIMAPClient::IMAPParseGenUrlAuth(char** txt)
{
	if (!mGenUrlAuthResults)
		return;

	while (**txt == ' ') (*txt)++;

	while (**txt && (**txt != ')'))
	{
		char* url = INETParseListString(txt);
		if (url)
		{
			mGenUrlAuthResults->push_back(url);
			delete[] url;
		}
		while (**txt == ' ') (*txt)++;
	}
}

// Parse URLFETCH response:
//   Simple (RFC 4467):   * URLFETCH "url" nstring ["url" nstring ...]
//   Extended (RFC 5524): * URLFETCH "url" (BODYPARTSTRUCTURE (...)) (BINARY nstring) [...]
void CIMAPClient::IMAPParseUrlFetch(char** txt)
{
	if (!mUrlFetchResults)
		return;

	while (**txt == ' ') (*txt)++;

	while (**txt && (**txt != ')'))
	{
		// Get URL
		char* url = INETParseListString(txt);
		if (!url)
			break;

		SUrlFetchItem item;
		item.mUrl = url;
		delete[] url;

		while (**txt == ' ') (*txt)++;

		// Detect extended vs simple form
		if (**txt == '(')
		{
			// Extended form: parenthesized metadata items
			while (**txt == '(')
			{
				(*txt)++;
				while (**txt == ' ') (*txt)++;

				if (::strncmpnocase(*txt, "BODYPARTSTRUCTURE", 17) == 0)
				{
					*txt += 17;
					while (**txt == ' ') (*txt)++;

					// BODYPARTSTRUCTURE value is a parenthesized body description
					if (**txt == '(')
					{
						char* bps = ::strmatchbra(txt);
						if (bps)
						{
							item.mBodyPartStructure = "(";
							item.mBodyPartStructure += bps;
							item.mBodyPartStructure += ")";
						}
					}
				}
				else if (::strncmpnocase(*txt, "BINARY", 6) == 0 &&
						 ((*txt)[6] == ' ' || (*txt)[6] == ')'))
				{
					*txt += 6;
					item.mIsBinary = true;
					while (**txt == ' ') (*txt)++;

					if (::strncmpnocase(*txt, "NIL", 3) == 0 &&
						((*txt)[3] == ')' || (*txt)[3] == ' ' || (*txt)[3] == '\0'))
					{
						*txt += 3;
						item.mDataIsNil = true;
					}
					else if (**txt != ')')
					{
						char* data = INETParseString(txt);
						if (data)
						{
							item.mData = data;
							delete[] data;
						}
					}
				}
				else if (::strncmpnocase(*txt, "BODY", 4) == 0 &&
						 ((*txt)[4] == ' ' || (*txt)[4] == ')'))
				{
					*txt += 4;
					item.mIsBinary = false;
					while (**txt == ' ') (*txt)++;

					if (::strncmpnocase(*txt, "NIL", 3) == 0 &&
						((*txt)[3] == ')' || (*txt)[3] == ' ' || (*txt)[3] == '\0'))
					{
						*txt += 3;
						item.mDataIsNil = true;
					}
					else if (**txt != ')')
					{
						char* data = INETParseString(txt);
						if (data)
						{
							item.mData = data;
							delete[] data;
						}
					}
				}

				// Skip to closing ')'
				while (**txt && **txt != ')') (*txt)++;
				if (**txt == ')') (*txt)++;
				while (**txt == ' ') (*txt)++;
			}
		}
		else if (::strncmpnocase(*txt, "NIL", 3) == 0 &&
				 ((*txt)[3] == ' ' || (*txt)[3] == '\0'))
		{
			// Simple form: NIL
			*txt += 3;
			item.mDataIsNil = true;
		}
		else
		{
			// Simple form: nstring data
			char* data = INETParseString(txt);
			if (data)
			{
				item.mData = data;
				delete[] data;
			}
			else
			{
				item.mDataIsNil = true;
			}
		}

		mUrlFetchResults->push_back(std::move(item));
		while (**txt == ' ') (*txt)++;
	}
}
