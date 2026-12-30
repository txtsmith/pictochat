// flags: -noThumb

// Runs WlTx_QueueMgmt then WlTx_StartQueue(1).

extern void WlTx_QueueMgmt(void);
extern void WlTx_StartQueue(int);
void WlTx_SendMgmt(void)
{
    WlTx_QueueMgmt();
    WlTx_StartQueue(1);
}
