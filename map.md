Store.h map:
Store
 ├─ products ─→ [P001 Coffee Beans] ─────────────→ [P002 Mug] ─→ NULL
 │                 head ↓          tail ↓              head=tail ↓
 │               [#1 qty2 $100] → [#2 qty4 $120]     [#3 qty4 $150]
 │
 ├─ carts ────→ [C1] ─→ NULL
 │                ↓ items
 │              [P001 x3] → [P002 x1] → NULL
 │
 ├─ promo:  active=1, A=P001, N=3, B=P002, P=80
 └─ revenue=0, cogs=0, gift_cost=0, next_batch_id=4

 //Linked list layout