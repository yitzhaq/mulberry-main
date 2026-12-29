/*
    Copyright (c) 2007 Cyrus Daboo. All rights reserved.
    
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

/* 
	CHTTPSession.cpp

	Author:			
	Description:	<describe the CHTTPSession class here>
*/

#include "CHTTPSession.h"

#include "CHTTPAuthorization.h"
#include "CHTTPDefinitions.h"
#include "CHTTPRequestResponse.h"
#include "CLog.h"
#include "CPreferences.h"
#include "CTCPException.h"
#include "os_dep.h"

#include <sstream>

using namespace http; 

CHTTPSession::CHTTPSession()
{
	mAuthorization = NULL;
	mConnectionState = eClosed;
}

CHTTPSession::CHTTPSession(const cdstring& host)
{
	mAuthorization = NULL;
	mHost = host;
	mConnectionState = eClosed;
}

CHTTPSession::~CHTTPSession()
{
	delete mAuthorization;
	mAuthorization = NULL;
}

// Do session global headers
void CHTTPSession::WriteHeaderToStream(std::ostream& os, const CHTTPRequestResponse* request) const
{
	// Write User-Agent header matching X-Mailer email header
	os << cHeaderUserAgent << cHeaderDelimiter << CPreferences::sPrefs->GetMailerDetails(false) << net_endl;

	// Write Accept-Encoding for methods that return response bodies
	if (request->MethodHasResponseBody())
	{
		cdstring ae;
#ifdef HAVE_BROTLI
		ae += "br;q=1.0, ";
#endif
#ifdef HAVE_ZSTD
		ae += "zstd;q=0.9, ";
#endif
		ae += "gzip;q=0.8, deflate;q=0.7, identity;q=0.1";
		os << cHeaderAcceptEncoding << cHeaderDelimiter << ae << net_endl;
	}

	// Write Authorization if present
	if (HasAuthorization())
		GetAuthorization()->GenerateAuthorization(os, request);
}

void CHTTPSession::SetHost(const cdstring& host)
{
	if (mHost != host)
	{
		mHost = host;
		
		// Always clear out authorization when host changes
		delete mAuthorization;
		mAuthorization = NULL;
	}
}

void CHTTPSession::NeedConnection()
{
	if (!IsConnectionOpen())
		OpenConnection();
}

void CHTTPSession::OpenConnection()
{
	if (mConnectionState != eOpen)
	{
		OpenSession();
		mConnectionState = eOpen;
	}
}

void CHTTPSession::CloseConnection()
{
	if (mConnectionState != eClosed)
	{
		CloseSession();
		mConnectionState = eClosed;
	}
}

void CHTTPSession::SendRequest(CHTTPRequestResponse* request)
{
	try
	{
		// First need a connection
		NeedConnection();
		
		// Now do the connection
		DoRequest(request);
		
		// Check the final connection state and close if that's what the server wants
		if (request->GetConnectionClose())
			CloseConnection();
	}
	catch(CNetworkException& ex)
	{
		CLOG_LOGCATCH(CNetworkException&);
		mConnectionState = eClosed;

		// Request was not completed
		ex.setdisconnect();

		CLOG_LOGRETHROW;
		throw;
	}
	catch(std::ios_base::failure&)
	{
		CLOG_LOGCATCH(std::ios_base::failure&);
		mConnectionState = eClosed;

		// iostream failure from dead socket is effectively a network error
		CTCPException ex(CTCPException::err_TCPAbort);
		ex.setdisconnect();

		CLOG_LOGTHROW(CTCPException, CTCPException::err_TCPAbort);
		throw ex;
	}
	catch(...)
	{
		CLOG_LOGCATCH(...);
		mConnectionState = eClosed;
		
		CLOG_LOGRETHROW;
		throw;
	}
}
