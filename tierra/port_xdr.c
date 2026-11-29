#include "portable.h"

#include <sys/types.h>

#include <string.h>

#include <netinet/in.h>

#include <sys/socket.h>

#include <rpc/types.h>
#include <rpc/xdr.h>

#include "port_xdr.h"

bool_t xdr_I8s(xdrs, objp)
    XDR *xdrs;
    I8s *objp;
{   return (xdr_char(xdrs, (char *)objp));
}

/*
 * xdr_I8u - XDR encode/decode function for I8u type
 */
bool_t xdr_I8u(xdrs, objp)
    XDR *xdrs;
    I8u *objp;
{   return (xdr_u_char(xdrs, objp));
}

/*
 * xdr_I16s - XDR encode/decode function for I16s type
 */
bool_t xdr_I16s(xdrs, objp)
    XDR *xdrs;
    I16s *objp;
{   return (xdr_short(xdrs, objp));
}

/*
 * xdr_I16u - XDR encode/decode function for I16u type
 */
bool_t xdr_I16u(xdrs, objp)
    XDR *xdrs;
    I16u *objp;
{   return (xdr_u_short(xdrs, objp));
}

/*
 * xdr_I32s - XDR encode/decode function for I32s type
 */
bool_t xdr_I32s(xdrs, objp)
    XDR *xdrs;
    I32s *objp;
{   return xdr_int(xdrs, (int *)objp);
}

/*
 * xdr_I32u - XDR encode/decode function for I32u type
 */
bool_t xdr_I32u(xdrs, objp)
    XDR *xdrs;
    I32u *objp;
{   return (xdr_u_int(xdrs, (unsigned int *)objp));
}

/*
 * xdr_N32u - XDR encode/decode function for N32u type
 */
bool_t xdr_N32u(xdrs, objp)
    XDR *xdrs;
    N32u *objp;
{   bool_t rtnval;

    *objp = ntohl(*objp);
    rtnval = xdr_I32u(xdrs, (I32u *)objp);
    *objp = htonl(*objp);
    return (rtnval);
}

/*
 * xdr_N16u - XDR encode/decode function for N16u type
 */
bool_t xdr_N16u(xdrs, objp)
    XDR *xdrs;
    N16u *objp;
{   bool_t rtnval;

    *objp = ntohs(*objp);
    rtnval = xdr_I16u(xdrs, objp);
    *objp = htons(*objp);
    return (rtnval);
}
