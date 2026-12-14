/*
 *     ____             _________                __                _
 *    / __ \___  ____ _/ /_  __(_)___ ___  ___  / /   ____  ____ _(_)____
 *   / /_/ / _ \/ __ `/ / / / / / __ `__ \/ _ \/ /   / __ \/ __ `/ / ___/
 *  / _, _/  __/ /_/ / / / / / / / / / / /  __/ /___/ /_/ / /_/ / / /__
 * /_/ |_|\___/\__,_/_/ /_/ /_/_/ /_/ /_/\___/_____/\____/\__, /_/\___/
 *                                                       /____/
 *
 *                 SharkSSL Embedded SSL/TLS Stack
 ****************************************************************************
 *   PROGRAM MODULE
 *
 *   $Id: MSLib.c 7186 2026-12-14 19:18:18Z wini $
 *
 *   COPYRIGHT:  Real Time Logic LLC, 2013 - 2026
 *
 *   This software is copyrighted by and is the sole property of Real
 *   Time Logic LLC.  All rights, title, ownership, or other interests in
 *   the software remain the property of Real Time Logic LLC. This
 *   software may only be used in accordance with the terms and
 *   conditions stipulated in the corresponding license agreement under
 *   which the software has been supplied. Any unauthorized use,
 *   duplication, transmission, distribution, or disclosure of this
 *   software is expressly forbidden.
 *
 *   This Copyright notice may not be removed or modified without prior
 *   written consent of Real Time Logic LLC.
 *
 *   Real Time Logic LLC. reserves the right to modify this software
 *   without notice.
 *
 *               https://realtimelogic.com
 ****************************************************************************
 */

#include "MSLib.h"
#include "../WsHandshake.ch"
#include <ctype.h>

/* Default end of HTTP respons */
static const U8 httpEOR[]={
   "\r\nConnection: Close\r\nServer: SharkSSL WebSocket Server\r\n\r\n"};


/************************* Helper functions ******************************/


U8*
msCpAndInc(U8* dest, int* dlen, const U8* src, int slen)
{
   int len=*dlen;
   if(!slen) slen=strlen((char*)src);
   len -= slen;
   if(!dest || len < 0) return 0;
   *dlen = len;
   memcpy(dest,src,slen);
   return dest+slen;
}


U8*
msB64Encode(U8* dest, int* dlen, const U8* src, int slen)
{
   return wsBase64Encode(dest, dlen, src, slen);
}


U8*
msstrstrn(U8* str, int slen, const U8* substr)
{
   const U8 *a, *b, *e;
   b = substr;
   e=str+slen;
   for ( ; str < e && *str; str++)
   {
      if (tolower(*str) != tolower(*b))
         continue;
      a = str;
      while(a < e)
      {
         if (*b == 0)
            return str;
         if (tolower(*a++) != tolower(*b++))
            break;
      }
      if (*b == 0)
         return str;
      b = substr;
   }
   return 0;
}


U8*
msi2a(U8* dest, int* dlen, U32 n)
{
   U8* ptr = dest;
   int l = *dlen;
   if(!dest) return 0;
   while(n && l)
   {
      *ptr++ = '0' + n % 10;
      n /= 10;
      l--;
   }
   if(l >= 0)
   {
      U8 tmp;
      U8* head=dest;
      U8* end=ptr;
      *dlen=l;
      while(ptr > head)
      {
         tmp=*--ptr;
         *ptr=*head;
         *head++=tmp;
      }
      return end;
   }
   return 0;
}



U8*
msRespCT(U8* dest, int* dlen, int contentLen, const U8* extHeader)
{
   static const U8  httpRespCL[] = {"HTTP/1.0 200 OK\r\nContent-Length: "};
   dest=msCpAndInc(dest,dlen,httpRespCL,sizeof(httpRespCL)-1);
   dest=msi2a(dest,dlen,contentLen);
   if(extHeader)
      dest = msCpAndInc(dest,dlen,extHeader, 0);
   return msCpAndInc(dest,dlen,httpEOR,sizeof(httpEOR)-1);
}



static U8*
getKeyVal(U8* key)
{
   U8* val=(U8*)strchr((char*)key,':');
   U8* end;
   if(!val) return 0;
   *val++=0;
   while(*val==' ' || *val=='\t') val++;
   end=val+strlen((char*)val);
   while(end>val && (end[-1]==' ' || end[-1]=='\t')) *--end=0;
   return val;
}

static int
msEqual(const U8* a, const char* b)
{
   while(*a && tolower(*a)==tolower((U8)*b)) { a++; b++; }
   return !*a && !*b;
}

static int
msToken(const U8* value, const char* token)
{
   int len=(int)strlen(token);
   while(*value)
   {
      const U8* end;
      const U8* next;
      while(*value==' ' || *value=='\t') value++;
      end=value;
      while(*end && *end!=',') end++;
      next=*end ? end+1 : end;
      while(end>value && (end[-1]==' ' || end[-1]=='\t')) end--;
      if(end-value==len && msstrstrn((U8*)value,len,(const U8*)token)==value)
         return TRUE;
      value=next;
   }
   return FALSE;
}


static int
wssCheckCredentials(WssProtocolHandshake* wph, U8* auth)
{
   const U8* expected = wph->b64Credent;
   size_t i, len;
   volatile unsigned diff = 0;
   if(!expected) return 0;
   if(!auth || !*expected || strlen((const char*)auth) < 6 ||
      msstrstrn(auth, 6, (const U8*)"Basic ") != auth)
      return -1;
   auth += 6;
   while(*auth == ' ') ++auth;
   len = strlen((const char*)expected);
   if(strlen((const char*)auth) != len) return -1;
   for(i = 0; i < len; ++i)
      diff |= expected[i] ^ auth[i];
   return diff ? -1 : 0;
}

/************************ End helper functions ****************************/

#ifdef MS_SEC
static int
MST_nonSecRead(struct MST* o,U8 **buf,U32 timeout)
{
   *buf = o->u.b.recBuf;
   return se_recv(o->sock, *buf, o->u.b.recBufSize, timeout);
}

static int
MST_nonSecWrite(struct MST* o,U8* buf, int len)
{
   return se_sendAll(o->sock, buf ? buf : o->u.b.sendBuf, len);
}

U8* MST_getSendBufPtr(MST* o)
{
   return  o->isSecure ?
      SharkSslCon_getEncBufPtr(o->u.sc) : o->u.b.sendBuf;
}

U16 MST_getSendBufSize(MST* o)
{
   return  o->isSecure ?
      SharkSslCon_getEncBufSize(o->u.sc) : o->u.b.sendBufSize;
}
#else
U8* MST_getSendBufPtr(MST* o)
{
   return o->b.sendBuf;
}

U16 MST_getSendBufSize(MST* o)
{
   return o->b.sendBufSize;
}
#endif

int
MST_read(struct MST* o,U8 **buf,U32 timeout)
{
#ifdef MS_SEC
   return  o->isSecure ?
      seSec_read(o->u.sc,o->sock,buf,timeout) : MST_nonSecRead(o,buf,timeout);
#else
   *buf = o->b.recBuf;
   return se_recv(o->sock, *buf, o->b.recBufSize, timeout);
#endif
}

int
MST_write(struct MST* o,U8* buf, int len)
{
   int sent;
   if(len < 0 || (!buf && len > MST_getSendBufSize(o))) return -1;
#ifdef MS_SEC
   sent = o->isSecure ?
      seSec_write(o->u.sc,o->sock,buf,len) : MST_nonSecWrite(o,buf,len);
#else
   sent = se_sendAll(o->sock, buf ? buf : o->b.sendBuf, len);
#endif
   if(sent != len)
   {
      if(se_sockValid(o->sock)) se_close(o->sock);
      return sent < 0 ? sent : -1;
   }
   return sent;
}


U8*
MS_respCT(MS* o, int* dlen, int contentLen, const U8* extHeader)
{
   *dlen = MST_getSendBufSize(&o->mst);
   return msRespCT(MST_getSendBufPtr(&o->mst), dlen, contentLen, extHeader);
}


/* Check the overall deadline in seconds and cap each socket wait at 100 ms. */
static U32
msHeaderWait(void* ctx)
{
   U32 elapsed = baGetUnixTime() - *(const U32*)ctx;
   return elapsed >= (MS_HTTP_TIMEOUT_MS + 999UL) / 1000UL ? 0 : 100;
}

/* Keep the one-read path zero copy. For split headers save only incomplete
   chunks in the send buffer. The final read may include WebSocket data. */
static int
msReadHeader(MS* o, U8** header, U8** end)
{
   static const U8 marker[] = "\r\n\r\n";
   MST* mst = &o->mst;
   int used = 0, matched = 0;
   int limit = MST_getSendBufSize(mst);
   U32 start = baGetUnixTime();
   for(;;)
   {
      U8* chunk;
      int i, rc;
      U32 wait = msHeaderWait(&start);
      if(!wait) return MS_ERR_READ_TMO;
#if defined(MS_SEC) && defined(SE_HAS_READ_DEADLINE)
      if(mst->isSecure)
         rc = seSec_readDeadline(mst->u.sc, mst->sock, &chunk, msHeaderWait, &start);
      else
#endif
         rc = MST_read(mst, &chunk, wait);
      if(rc < 0) return MS_ERR_READ;
      if(!rc || !msHeaderWait(&start)) return MS_ERR_READ_TMO;
      for(i = 0; i < rc; ++i)
      {
         if(i >= limit - used) return MS_ERR_HTTP_HEADER_OVERFLOW;
         if(!chunk[i]) return MS_ERR_INVALID_HTTP;
         if(chunk[i] == marker[matched]) ++matched;
         else matched = chunk[i] == '\r' ? 1 : 0;
         if(matched == 4)
         {
            U8* base = chunk;
            if(used)
            {
               int capacity;
#ifdef MS_SEC
               if(mst->isSecure)
               {
                  base = SharkSslCon_getBuf(mst->u.sc);
                  capacity = SharkSslCon_getBufLen(mst->u.sc);
               }
               else
               {
                  base = mst->u.b.recBuf;
                  capacity = mst->u.b.recBufSize;
               }
#else
               capacity = mst->b.recBufSize;
#endif
               if(rc > capacity - used) return MS_ERR_HTTP_HEADER_OVERFLOW;
               memmove(base + used, chunk, rc);
               memcpy(base, MST_getSendBufPtr(mst), used);
            }
            *header = base;
            *end = base + used + i + 1;
            o->rs.overflowLen = rc - i - 1;
            o->rs.overflowPtr = o->rs.overflowLen ? *end : 0;
            return 0;
         }
      }
      if(rc >= limit - used) return MS_ERR_HTTP_HEADER_OVERFLOW;
      memcpy(MST_getSendBufPtr(mst) + used, chunk, rc);
      used += rc;
   }
}

int
MS_webServer(MS* o, WssProtocolHandshake* wph)
{
   int i,rc;
   int sblen=0;
   U8* end;
   U8* rbuf;
   U8* sbuf=0;
   U8* ptr=0;
   int hIx=0; /* HTTP header index */
   int delayOnSend=FALSE;

   /* Extracted HTTP header values */
   U8* key=0;
   U8* auth=0;
   U8* version=0;
   U8* host=0;
   int upgrade=0,connection=0,invalid=0;
   wph->request=0;
   wph->origin=0;

#ifdef MS_SEC
   if(o->mst.isSecure)
   {
      if( (rc = seSec_handshake(o->mst.u.sc, o->mst.sock, 3000, 0)) <= 0 )
      {
         xprintf(("SSL handshake failed %d\n", rc));
         return MS_ERR_SSL_HANDSHAKE;
      }
   }
#endif

   rc = msReadHeader(o, &rbuf, &end);
   if(rc) return rc;
   for(ptr = rbuf ; ptr < end;)
   {
      U8* next;
      next = msstrstrn(ptr, end-ptr, (U8*)"\r\n");
      if(next)
      {
         *next = 0;
         if(next==ptr) break;
         if(wph->request)
         {
            wph->hKeys[hIx]=ptr;
            wph->hVals[hIx]=getKeyVal(ptr);
            if(!wph->hVals[hIx]) return MS_ERR_INVALID_HTTP;
            hIx++;
            if(hIx == MAX_HTTP_H_SIZE)
               return MS_ERR_HTTP_HEADER_OVERFLOW;
         }
         else
            wph->request=ptr;
         ptr = next + 2;
      }
      else break;
   }
   wph->hKeys[hIx]=wph->hVals[hIx]=0;
   if(!wph->request)
   {
      xprintf(("Cannot validate HTTP request header\n"));
      return MS_ERR_INVALID_HTTP;
   }
   for(i = 0; i < hIx; i++)
   {
      ptr = wph->hKeys[i];
      if(msEqual(ptr,"Sec-WebSocket-Key"))
      {
         if(key) invalid=TRUE;
         key=wph->hVals[i];
      }
      else if(msEqual(ptr,"Sec-WebSocket-Version"))
      {
         if(version) invalid=TRUE;
         version=wph->hVals[i];
      }
      else if(msEqual(ptr,"Host"))
      {
         if(host) invalid=TRUE;
         host=wph->hVals[i];
      }
      else if(msEqual(ptr,"Upgrade"))
         upgrade|=msToken(wph->hVals[i],"websocket");
      else if(msEqual(ptr,"Connection"))
         connection|=msToken(wph->hVals[i],"Upgrade");
      else if(msEqual(ptr,"Authorization"))
      {
         if(auth) invalid=TRUE;
         auth=wph->hVals[i];
      }
      else if(msEqual(ptr,"Origin"))
      {
         if(wph->origin) invalid=TRUE;
         wph->origin=wph->hVals[i];
      }
      else if(msEqual(ptr,"User-Agent") &&
              msstrstrn(wph->hVals[i],200,(U8*)"Safari"))
         delayOnSend=TRUE;
   }
   if(key || version || upgrade)
   {
      U8* http=(U8*)strrchr((char*)wph->request,' ');
      if(invalid || !key || !version || !host || !*host || !upgrade ||
         !connection || strncmp((char*)wph->request,"GET ",4) || !http ||
         strcmp((char*)http," HTTP/1.1") || strcmp((char*)version,"13") ||
         strlen((char*)key)!=24 ||
         strspn((char*)key,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/")!=22 ||
         key[22]!='=' || key[23]!='=' || !strchr("AQgw",key[21]))
         invalid=TRUE;
   }
   sblen=MST_getSendBufSize(&o->mst);
   sbuf=MST_getSendBufPtr(&o->mst); /* Using zero copy SharkSSL API */
   if(key && wph->allowedOrigin &&
      (!*wph->allowedOrigin || !wph->origin ||
       strcmp(wph->allowedOrigin, (const char*)wph->origin)))
   {
      static const U8 rsp[]={"HTTP/1.1 403 Forbidden\r\nConnection: close\r\nContent-Length: 0\r\n\r\n"};
      ptr=msCpAndInc(sbuf,&sblen,rsp,sizeof(rsp)-1);
      rc=ptr ? MS_ERR_ORIGIN : MS_ERR_ALLOC;
   }
   else if(wssCheckCredentials(wph, auth))
   {
      static const U8 ecode[]={"<h1>Unauthorized</h1>"};
      static const U8 rsp[] = {
         "HTTP/1.1 401 Unauthorized\r\n"
         "Content-Length: 21\r\n"
         "WWW-Authenticate: Basic realm=\""};
      const U8* realm = wph->realm ? wph->realm : (const U8*)"SharkSSL";
      ptr=msCpAndInc(sbuf,&sblen,rsp,sizeof(rsp)-1);
      ptr=msCpAndInc(ptr,&sblen,realm,strlen((char*)realm));
      ptr=msCpAndInc(ptr,&sblen,(const U8*)"\"",1);
      ptr=msCpAndInc(ptr,&sblen,httpEOR,sizeof(httpEOR)-1);
      if((ptr=msCpAndInc(ptr,&sblen,ecode,21)) != 0)
      {
         rc=MS_ERR_AUTHENTICATION;
      }
      else
         rc=MS_ERR_ALLOC;
   }
   else if(invalid)
   {
      static const U8 rsp[]={"HTTP/1.1 400 Bad Request\r\nConnection: close\r\nContent-Length: 0\r\n\r\n"};
      ptr=msCpAndInc(sbuf,&sblen,rsp,sizeof(rsp)-1);
      rc=ptr ? MS_ERR_INVALID_HTTP : MS_ERR_ALLOC;
   }
   else if(key) /* Valid WebSocket request */
   {
      static const U8 wsUpgrade[]={
         "HTTP/1.1 101 Switching Protocols\r\n"
         "Upgrade: websocket\r\n"
         "Connection: Upgrade\r\n"
         "Sec-WebSocket-Accept: "}; 
      U8 digest[SHARKSSL_SHA1_HASH_LEN];
      if(wsAcceptDigest(key, digest)) return MS_ERR_WEBSOCKET_HASH;
      ptr=msCpAndInc(sbuf,&sblen,wsUpgrade,sizeof(wsUpgrade)-1);
      ptr=msB64Encode(ptr, &sblen, digest, sizeof(digest));
      if((ptr=msCpAndInc(ptr,&sblen,(U8*)"\r\n\r\n", 4)) != 0)
         rc=0; /* OK */
      else
         rc = MS_ERR_ALLOC;
   }
   else /* Not a WebSocket connection. Check if it's a GET request */
   {
      int found=0;
      rc = MS_ERR_NOT_WEBSOCKET;
      ptr = wph->request;
      if(ptr[0] == 'G' && ptr[1] == 'E' && ptr[2] == 'T')
      {
         ptr+=3;
         while(*ptr && *ptr == ' ') ptr++;
         end=ptr;
         while(*end && *end != ' ') end++;
         if(*end && wph->fetchPage)
         {
            *end=0;
            found = wph->fetchPage(wph->fetchPageHndl,&o->mst,ptr);
            if(found) /* found or err */
            {
               ptr=0; /* HTTP response sent */
               if(delayOnSend)
                  MST_read(&o->mst,&rbuf,300);
            }
         }
      }
      if( ! found )
      {
         static const U8 ecode[]={"<h1>Not Found</h1>"};
         static const U8 rsp[] = {
            "HTTP/1.0 404 Not Found\r\n"
            "Content-Length: 18"};
         ptr=msCpAndInc(sbuf,&sblen,rsp,sizeof(rsp)-1);
         ptr=msCpAndInc(ptr,&sblen,httpEOR,sizeof(httpEOR)-1);
         if((ptr=msCpAndInc(ptr,&sblen,ecode,18)) == 0)
            rc = MS_ERR_ALLOC;
      }
   }
   if(ptr && rc != MS_ERR_ALLOC)
   {
      /* Flush using zero copy API i.e. buf is 0 (NULL) */
      if(MST_write(&o->mst, 0, ptr-sbuf) < 0)
         rc = MS_ERR_WRITE;
   }
   return rc;
}


U8*
MS_prepSend(MS* o, int extSize, int* maxSize)
{
   U8* buf=MST_getSendBufPtr(&o->mst);
   int len=MST_getSendBufSize(&o->mst);
   if(extSize)
   {
      buf[1] = 126;
      if(maxSize) *maxSize = len - 4;
      return buf+4;
   }
   buf[1] = 0;
   if(maxSize) *maxSize = len - 2;
   return buf+2;
}



int
MS_send(MS* o, U8 opCode, int len)
{
   U8* buf=MST_getSendBufPtr(&o->mst);
   buf[0] = opCode;
   if( buf[1] == 126 )
   {
      if(len < 126) return MS_ERR_BUF_UNDERFLOW;
      if(len > 0xFFFF) return MS_ERR_BUF_OVERFLOW; /* Max length of 2^16 */
      buf[2] = (U8)((unsigned)len >> 8); /* high */
      buf[3] = (U8)len; /* low */
   }
   else
   {
      if(len > 125) return MS_ERR_BUF_OVERFLOW;
      buf[1] = (U8)len;
   }
   /* We must set length to zero when using the zero copy SharkSSL API */
   return MST_write(&o->mst, 0, len + (buf[1] == 126 ? 4 : 2));
}


int
MS_write(MS *o, U8 opCode, const void* data, int len)
{
   int rc;
   U8* ptr = (U8*)data;
   for(;;)
   {
      int chunk;
      U8* buf;
      /*Note: rc is SharkSSL maxLen i.e. buffer size and this cannot be < 125*/
      buf = MS_prepSend(o, len > 125, &rc);
      chunk = len < rc ? len : rc;
      memcpy(buf,ptr,chunk);
      len -= chunk;
      if( (rc=MS_send(o,opCode,chunk)) < 0 )
         return rc;
      if(len == 0) break;
      ptr += chunk;
   }
   return 0;
}


int
MS_close(MS *o, int statusCode)
{
   if(se_sockValid(o->mst.sock))
   {
      U8* ctrlBuf=MS_prepSend(o, FALSE, 0);
      if(statusCode)
      {
         /* 2 byte status code RFC6455 5.5.1 */
         ctrlBuf[0] = (U8)((unsigned)statusCode >> 8); /* high */
         ctrlBuf[1] = (U8)statusCode; /* low */
         MS_send(o,WSOP_Close,2);
      }
      else
         MS_send(o,WSOP_Close,0);
   }
   se_close(o->mst.sock);
   return statusCode < 0 ? statusCode : -statusCode;
}


static int
MS_rawRead(MS* o, U8 **buf, U32 timeout)
{
   U8* ptr;
   int i,len,maxlen;
   int newFrame=FALSE;
   o->rs.isTimeout=0;
   if(o->rs.overflowPtr) /* Previous frame: Consumed more than frame length */
   {
      len = o->rs.overflowLen;
      ptr = o->rs.overflowPtr;
      o->rs.overflowPtr=0;
   }
   else
   {
     L_readMore:
      if( (len=MST_read(&o->mst, buf, timeout)) <= 0 )
      {
         if(len<0) o->rs.frameHeaderIx=0;
         o->rs.isTimeout = len==0;
         return len;
      }
      ptr = *buf;
   }
   while(o->rs.frameHeaderIx<2)
   {
      if(!len) goto L_readMore;
      newFrame=TRUE;
      o->rs.frameHeader[o->rs.frameHeaderIx++]=*ptr++;
      len--;
   }
   if(!(o->rs.frameHeader[1]&0x80) || (o->rs.frameHeader[0]&0x70) ||
      ((o->rs.frameHeader[0]&8) &&
       (!(o->rs.frameHeader[0]&0x80) || (o->rs.frameHeader[1]&0x7F)>125)))
      return MS_close(o,1002);
   if((o->rs.frameHeader[1]&0x7F)==127) return MS_close(o,1009);
   /*Do we have a complete frame header? Loop: cp header and decrement 'len' */
   while( o->rs.frameHeaderIx < 6 ||
          (o->rs.frameHeaderIx < 8 && (o->rs.frameHeader[1] & 0x7F) > 125) )
   {
      if(len == 0) /* If we need more data */
         goto L_readMore; /* Read from socket */
      newFrame=TRUE;
      o->rs.frameHeader[o->rs.frameHeaderIx++] = *ptr++;
      len--;
   }
   if(newFrame) /* Start of new frame */
   {
      o->rs.bytesRead=0;
      if(o->rs.frameHeaderIx == 6)
      {
         o->rs.frameLen = o->rs.frameHeader[1] & 0x7F;
         o->rs.maskPtr = o->rs.frameHeader+2;
      }
      else
      {
         baAssert(o->rs.frameHeaderIx == 8);
         o->rs.frameLen = (int)(((U16)o->rs.frameHeader[2]) << 8);
         o->rs.frameLen |= o->rs.frameHeader[3];
         if(o->rs.frameLen<126) return MS_close(o,1002);
         o->rs.maskPtr = o->rs.frameHeader+4;
      }
   }
   *buf = ptr; /* Adjust payload for consumed header (rec or overflow data) */
   /* payload data is masked: RFC6455 5.3.  Client-to-Server Masking */
   maxlen = o->rs.bytesRead+len;
   if(maxlen > o->rs.frameLen)
      maxlen = o->rs.frameLen;
   for(i=o->rs.bytesRead ; i < maxlen; i++,ptr++)
   {
      /* orig-octet-i = masked-octet-i XOR (maskPtr[i MOD 4]) */
      *ptr ^= o->rs.maskPtr[i&3];
   }
   o->rs.bytesRead += len;
   if(o->rs.bytesRead >= o->rs.frameLen)
   {
      if(o->rs.bytesRead > o->rs.frameLen) /* Read overflow */
      {
         o->rs.overflowLen = o->rs.bytesRead - o->rs.frameLen;
         o->rs.bytesRead = o->rs.frameLen;
         len -= o->rs.overflowLen;
         baAssert(len >= 0);
         o->rs.overflowPtr = ptr;
      }
      o->rs.frameHeaderIx=0; /* Prepare for next frame */
   }
   return len;
}


int
MS_read(MS* o, U8 **buf, U32 timeout)
{
   int len;
   U8* ctrlBuf=0;
  L_readMore:
   len = MS_rawRead(o, buf, timeout);
   /* A partial control frame must finish within this call's read timeout. */
   if(!len && o->rs.isTimeout && o->rs.frameHeaderIx &&
      (o->rs.frameHeader[0]&8))
      return MS_close(o,1001);
   if(len >= 0 && !o->rs.isTimeout)
   {
      switch(o->rs.frameHeader[0])
      {
         case WSOP_Text:
         case WSOP_Binary:
            break;

         /* Control frames below */

         case WSOP_Close:
         case WSOP_Ping:
         case WSOP_Pong: /* RFC allows unsolicited pongs */
            if(!ctrlBuf)
               ctrlBuf=MS_prepSend(o, FALSE, 0);
            if(MST_getSendBufSize(&o->mst)<o->rs.frameLen+2)
               return MS_close(o,1009);
            if(o->rs.frameLen)
            {
               /* Cursor is bytesRead - len */
               if(o->rs.frameLen > 125) /* not allowed */
                  return MS_close(o, 1002);
               memcpy(ctrlBuf + o->rs.bytesRead - len, *buf, len);
               if(o->rs.bytesRead < o->rs.frameLen)
                  goto L_readMore;
            }
            if(o->rs.frameHeader[0]==WSOP_Close)
            {
               int code=1000;
               if(o->rs.frameLen==1) return MS_close(o,1002);
               if(o->rs.frameLen>=2)
               {
                  code=((int)ctrlBuf[0]<<8)|ctrlBuf[1];
                  if(!((code>=1000 && code<=1014 && code!=1004 &&
                        code!=1005 && code!=1006) || (code>=3000 && code<5000)))
                     return MS_close(o,1002);
               }
               MS_close(o,1000);
               return -code;
            }
            if(o->rs.frameHeader[0] == WSOP_Ping)
               MS_send(o,WSOP_Pong,o->rs.frameLen);
            goto L_readMore;

         default:  /* Unkown opcode (rsp 1002) or FIN=0 (rsp 1008) */
            return MS_close(o, 0x80 & o->rs.frameHeader[0] ? 1002 : 1008);
      }
   }
   return len;
}
