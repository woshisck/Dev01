-- EXP-01 临时试做值。时间用游戏分钟，概率用百分数，CP 为整数。
return {
    firstVisit=2, visit=12, wait=20,
    -- 木窗初开专用。每次购买都要有真实顾客与足量现货，消息本身不生成订单。
    samplePrice=12, firstBudget=12, shiftBudget=12, shiftDay=4,
    shiftWait=16, secondDelay=5, shiftEnd=30, -- 从开市起计的客流时间，单位为分钟
    passerMinutes=3, -- 沿街路人停到窗前至伸手的时间
    cateringEvery=5, cateringDue=17*60, cateringPrice=12, cateringQty=2,
    firstOfferWait=40, -- 首次还价留够往返食品台和做一份鱼的时间
    protectFirstOffer=true, -- 新手首日的首位顾客在等议价时，不叠加随机失窃
    display=3, maxPrice=9999, -- 默认陈列数，最终取仓库可售量和此数中的较小值
    portion=3, discount=1, specialEvery=3, -- 批量和每第三位来客可就越权单请示
    unattended=15, noticed=45, compensation=15, reputation=2,
    theftItem="Minnow", shopkeeper=6, -- street 街贩渠道，沿用商行负责人的往来记录
}
